#include <print>

namespace crystal::log {
    namespace {
        std::pair<std::recursive_mutex, Lines>& backlog() {
            static std::pair<std::recursive_mutex, Lines> instance{};

            return instance;
        }
    }

    void read(const std::function_ref<void(const Lines&)> reader) {
        auto& [mutex, lines] = backlog();
        const std::scoped_lock _{mutex};
        reader(lines);
    }

    void clear() {
        auto& [mutex, lines] = backlog();
        const std::scoped_lock _{mutex};
        lines.clear();
    }

    void write(const Level level, const std::string_view message) {
        static std::mutex sink_mutex{};

        static const auto sinks = [] {
            const auto file = Module::self().path().replace_extension(".log");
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
        const auto line = std::format("{:%F %T}Z [{}] {:<5} {}\n", now, std::this_thread::get_id(), level, message);

        {
            const std::scoped_lock _{sink_mutex};

            for (auto* const sink : sinks) {
                std::fwrite(line.data(), 1uz, line.size(), sink);
            }
        }

        auto& [mutex, lines] = backlog();
        const std::scoped_lock _{mutex};

        lines.append_range(message | std::views::split('\n') | std::views::transform([level](const auto part) {
            return Line{
                .level = level,
                .text = std::string{std::from_range, part},
            };
        }));

        lines.erase(lines.begin(), lines.end() - static_cast<std::ptrdiff_t>(std::min(lines.size(), 4096uz)));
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
