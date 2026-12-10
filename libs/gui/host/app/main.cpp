#include <charconv>
#include <cstddef>
#include <cstdio>
#include <filesystem>
#include <imgui.h>
#include <iterator>
#include <limits>
#include <optional>
#include <print>
#include <ranges>
#include <span>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>
#include <windows.h>

#include "core/config.hpp"
#include "core/config_json.hpp"
#include "core/reflect.hpp"
#include "core/text.hpp"
#include "gui/host/scene.hpp"
#include "gui/host/surface.hpp"
#include "gui/host/window.hpp"
#include "gui/input.hpp"
#include "gui/json.hpp"
#include "gui/overlay.hpp"
#include "gui/theme.hpp"

namespace crystal::gui::host {
    namespace {
        constexpr std::string_view usage{
            "gui_host [--backend d3d11] [--warp] [--hidden] [--size 1920x1080]\n"
            "         [--frames N [--keys Insert,DownArrow,Enter] [--screenshot file.bmp]]\n"
            "\n"
            "Without --frames the window stays open and the menu's settings are saved between runs.\n"
            "With it the run is scripted: the settings are the defaults, every frame is 1/60 s long,\n"
            "one key of --keys is pressed every few frames, a letter or digit typing itself too, and\n"
            "the last frame is saved as --screenshot.\n"
        };

        // ImGui's position of a mouse that is not there: a scripted run draws the same wherever the real one is.
        constexpr ImVec2 no_cursor{-std::numeric_limits<float>::max(), -std::numeric_limits<float>::max()};
        constexpr auto frames_per_save = 60;
        constexpr auto first_key_frame = 4;
        constexpr auto frames_per_key = 4;

        struct Options {
            Api backend;
            bool warp;
            bool hidden;
            int width = 1920;
            int height = 1080;
            std::optional<int> frames;
            std::vector<input::Key> keys;
            std::optional<std::filesystem::path> screenshot;
        };

        [[nodiscard]] std::optional<int> number(const std::string_view text) {
            int value{};
            const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);

            return error == std::errc{} and end == text.data() + text.size() and value > 0 ? std::optional{value} : std::nullopt;
        }

        [[nodiscard]] bool assign(Options& options, const std::string_view flag, const std::string_view value) {
            if (flag == "--backend") {
                const auto api = reflect::enum_value<Api>(value);
                options.backend = api.value_or(options.backend);

                return api.has_value();
            }

            if (flag == "--size") {
                const auto dimensions = split_once(value, 'x');
                if (not dimensions) {
                    return false;
                }

                const auto width = number(dimensions->first);
                const auto height = number(dimensions->second);
                options.width = width.value_or(options.width);
                options.height = height.value_or(options.height);

                return width and height;
            }

            if (flag == "--frames") {
                options.frames = number(value);

                return options.frames.has_value();
            }

            if (flag == "--keys") {
                for (const auto name : value | std::views::split(',')) {
                    const auto key = input::key_named(std::string_view{name});

                    if (not key) {
                        return false;
                    }

                    options.keys.push_back(*key);
                }

                return true;
            }

            if (flag == "--screenshot") {
                options.screenshot = value;

                return true;
            }

            return false;
        }

        [[nodiscard]] std::optional<Options> parsed(const std::span<const std::string_view> arguments) {
            Options options{};

            for (auto at = arguments.begin(); at != arguments.end(); ++at) {
                if (*at == "--warp") {
                    options.warp = true;
                } else if (*at == "--hidden") {
                    options.hidden = true;
                } else if (std::next(at) == arguments.end() or not assign(options, *at, *std::next(at))) {
                    return std::nullopt;
                } else {
                    ++at;
                }
            }

            const auto needs_frames = options.screenshot or not options.keys.empty();

            return needs_frames and not options.frames ? std::nullopt : std::optional{std::move(options)};
        }

        void press_scripted(const std::span<const input::Key> keys, const int frame) {
            const auto since_first = frame - first_key_frame;
            const auto index = static_cast<std::size_t>(since_first / frames_per_key);
            const auto phase = since_first % frames_per_key;

            if (since_first < 0 or index >= keys.size() or phase > 1) {
                return;
            }

            const std::string_view name{ImGui::GetKeyName(keys[index])};
            const auto down = phase == 0;

            input::post_key(keys[index], down);

            if (down and name.size() == 1uz) {
                input::post_character(static_cast<wchar_t>(ascii_lower(name.front())));
            }
        }

        // A scripted run starts from the defaults and keeps nothing; any other keeps its settings in config.json of the
        // data folder.
        void run(const Options& options) {
            const auto scripted = options.frames.has_value();
            config::Live<Settings> defaults{};
            std::optional<config::Stored<Settings>> saved{};

            if (not scripted) {
                saved.emplace("config.json");
            }

            Context context{};
            Window window{L"crystal gui host", options.width, options.height, not options.hidden};
            const auto shown = surface(options.backend, window.handle(), options.warp);
            Scene scene{saved ? *saved : defaults};

            for (auto index = 0; Window::pump() and index != options.frames.value_or(-1); ++index) {
                auto frame = window.frame();

                if (frame.size.x <= 0.0f or frame.size.y <= 0.0f) {
                    ::Sleep(50u);

                    continue;
                }

                if (scripted) {
                    frame.cursor = no_cursor;
                    frame.focused = true;
                    frame.step = 1.0f / 60.0f;
                    press_scripted(options.keys, index);
                }

                shown->begin(theme::grey(0.0f));

                context.present(shown->backend(), frame, [&] {
                    scene.frame();
                });

                if (options.screenshot and index + 1 == options.frames) {
                    save_bmp(shown->pixels(), *options.screenshot);
                }

                shown->show();

                if (saved and index % frames_per_save == 0) {
                    saved->sync();
                }
            }

            if (saved) {
                saved->sync();
            }
        }
    }
}

int main(const int count, const char* const* const values) {
    const std::vector<std::string_view> arguments{values + 1, values + count};
    const auto options = crystal::gui::host::parsed(arguments);

    if (not options) {
        std::print(stderr, "{}", crystal::gui::host::usage);

        return 2;
    }

    crystal::gui::host::run(*options);

    return 0;
}
