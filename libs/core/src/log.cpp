#include <array>
#include <cerrno>
#include <chrono>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <format>
#include <functional>
#include <mutex>
#include <print>
#include <ranges>
#include <string>
#include <string_view>
#include <system_error>
#include <thread>
#include <utility>
#include <windows.h>

#include "core/guarded.hpp"
#include "core/log.hpp"
#include "core/module.hpp"
#include "core/reflect.hpp"

namespace crystal::log {
    namespace {
        constexpr auto backlog_limit = 4096uz;
        constexpr auto stack_capacity = 1024uz;

        struct StackWriter {
            char* data{};
            std::size_t capacity{};
            std::size_t size{};
            bool overflow{};

            using difference_type = std::ptrdiff_t;

            struct Proxy {
                StackWriter* writer;

                const Proxy& operator=(const char character) const {
                    if (writer->size < writer->capacity) {
                        writer->data[writer->size++] = character;
                    } else {
                        writer->overflow = true;
                    }

                    return *this;
                }
            };

            Proxy operator*() {
                return {.writer = this};
            }

            StackWriter& operator++() {
                return *this;
            }

            StackWriter& operator++(int) {
                return *this;
            }
        };

        Guarded<Lines>& backlog() {
            static Guarded<Lines> instance{};

            return instance;
        }
    }

    void read(const std::function_ref<void(const Lines&)> reader) {
        backlog().with([reader](const Lines& lines) {
            reader(lines);
        });
    }

    void clear() {
        backlog().with([](Lines& lines) {
            lines.clear();
        });
    }

    void write_sinks(const Level level, const std::string_view message) {
        static std::mutex sink_mutex{};

        static const auto sinks = [] {
            auto file = Module::self().path();
            file.replace_extension(".log");
            const std::array all{stdout, ::_wfopen(file.c_str(), L"wb")};

            if (all.back() == nullptr) {
                std::println(stderr, "cannot open log: {}", std::generic_category().message(errno));
                std::abort();
            }

            for (auto* const sink : all) {
                std::setvbuf(sink, nullptr, _IONBF, 0);
            }

            return all;
        }();

        const auto now = std::chrono::floor<std::chrono::milliseconds>(std::chrono::system_clock::now());
        std::array<char, stack_capacity> buffer{};
        const auto [end, needed] = std::format_to_n(
            buffer.data(),
            static_cast<std::ptrdiff_t>(buffer.size()),
            "{:%F %T}Z [{}] {:<5} {}\n",
            now,
            std::this_thread::get_id(),
            level,
            message
        );

        std::string fallback{};
        std::string_view line{buffer.data(), end};

        if (static_cast<std::size_t>(needed) > buffer.size()) {
            fallback = std::format("{:%F %T}Z [{}] {:<5} {}\n", now, std::this_thread::get_id(), level, message);
            line = fallback;
        }

        const std::scoped_lock _{sink_mutex};

        for (auto* const sink : sinks) {
            std::fwrite(line.data(), 1uz, line.size(), sink);
        }
    }

    void write(const Level level, const std::string_view message) {
        write_sinks(level, message);

        backlog().with([level, message](Lines& lines) {
            for (const auto part : message | std::views::split('\n')) {
                const std::string_view slice{part};

                if (lines.size() == backlog_limit) {
                    Line reused{std::move(lines.front())};
                    lines.pop_front();
                    reused.level = level;
                    reused.text.assign(slice);
                    lines.push_back(std::move(reused));
                } else {
                    lines.push_back(Line{
                        .level = level,
                        .text = std::string{slice},
                    });
                }
            }
        });
    }

    void write_formatted(const Level level, const std::string_view pattern, const std::format_args args) {
        std::array<char, stack_capacity> buffer{};
        const auto writer = std::vformat_to(
            StackWriter{
                .data = buffer.data(),
                .capacity = buffer.size(),
            },
            pattern,
            args
        );

        if (not writer.overflow) {
            write(level, {buffer.data(), writer.size});
        } else {
            write(level, crystal::vformat(pattern, args));
        }
    }

    void open_console() {
        if (::AllocConsole() == 0) {
            return;
        }

        for (auto* const stream : {stdout, stderr}) {
            if (std::freopen("CONOUT$", "w", stream) == nullptr) {
                std::abort();
            }

            std::setvbuf(stream, nullptr, _IONBF, 0);
        }
    }
}
