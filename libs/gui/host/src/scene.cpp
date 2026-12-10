#include <array>
#include <cmath>
#include <cstddef>
#include <functional>
#include <imgui.h>
#include <optional>
#include <ranges>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "core/config.hpp"
#include "core/cstring_view.hpp"
#include "core/ranges.hpp"
#include "core/text.hpp"
#include "gui/canvas.hpp"
#include "gui/host/scene.hpp"

namespace crystal::gui::host {
    namespace {
        const auto sample_dvars = std::to_array<Console::DvarInfo>({
            {
                .name = "cg_fov",
                .value = "90",
                .reset = "65",
                .description = "The field of view angle in degrees",
                .domain = "Domain is any number from 65 to 120",
            },
            {
                .name = "cg_fovScale",
                .value = "1",
                .reset = "1",
                .description = "Scale applied to the field of view",
                .domain = "Domain is any number from 0.2 to 2",
            },
            {
                .name = "r_fullbright",
                .value = "0",
                .reset = "0",
                .description = "Toggles rendering without lighting",
                .domain = "Domain is 0 or 1",
            },
            {
                .name = "glass_mode",
                .value = "frosted",
                .reset = "clear",
                .description = "Backdrop glass finish",
                .domain = "Domain is one of the following:\n   0: clear\n   1: frosted\n   2: tinted",
                .enumeration = true,
            },
        });

        const auto sample_commands = std::to_array<std::string_view>({
            "clear",
            "echo",
            "map",
            "quit",
            "set",
        });

        const auto names = std::to_array<std::string>({
            "glass_clear",
            "glass_frosted",
            "glass_tinted",
            "shadow_soft",
            "shadow_hard",
            "outline",
        });

        [[nodiscard]] std::vector<Console::Match> console_entries() {
            std::vector<Console::Match> matches{};

            for (const auto& dvar : sample_dvars) {
                matches.push_back({
                    .name = dvar.name,
                    .value = dvar.value,
                    .detail = dvar.description,
                    .kind = Console::MatchKind::dvar,
                });
            }

            for (const auto command : sample_commands) {
                matches.push_back({
                    .name = std::string{command},
                    .kind = Console::MatchKind::command,
                });
            }

            return matches;
        }

        [[nodiscard]] std::optional<Console::DvarInfo> console_dvar(const CStringView name) {
            return sample_dvars | find_if([name](const Console::DvarInfo& info) {
                return iequals(info.name, name);
            });
        }

        [[nodiscard]] std::optional<std::string> console_command(const CStringView name) {
            return (sample_commands | find_if([name](const std::string_view candidate) {
                return iequals(candidate, name);
            })).transform([](const std::string_view candidate) {
                return std::string{candidate};
            });
        }

        [[nodiscard]] std::vector<Console::Match> console_arguments(const Console::Context& context) {
            if (context.command == "set" and context.arg_index == 1uz) {
                return sample_dvars
                    | std::views::transform([](const Console::DvarInfo& dvar) {
                        return Console::Match{
                            .name = dvar.name,
                            .value = dvar.value,
                            .detail = dvar.description,
                            .kind = Console::MatchKind::dvar,
                        };
                    })
                    | std::ranges::to<std::vector>();
            }

            if (context.arg_index == 1uz) {
                if (const auto dvar = sample_dvars | find_if([&](const Console::DvarInfo& entry) {
                    return iequals(entry.name, context.command);
                })) {
                    std::vector<Console::Match> values{};
                    values.push_back({
                        .name = dvar->value,
                        .value = dvar->value == dvar->reset ? "current, default" : "current",
                        .kind = Console::MatchKind::argument,
                    });

                    if (dvar->value != dvar->reset) {
                        values.push_back({
                            .name = dvar->reset,
                            .value = "default",
                            .kind = Console::MatchKind::argument,
                        });
                    }

                    return values;
                }
            }

            return {};
        }

        void paint_backdrop(const Backdrop& backdrop, const input::Binding& toggle) {
            const auto& [speed, shapes, text] = backdrop;
            const auto canvas = Canvas::screen();
            const auto size = ImGui::GetIO().DisplaySize / canvas.scale;
            const auto time = static_cast<float>(ImGui::GetTime()) * speed;
            auto& list = *canvas.list;

            list.AddRectFilledMultiColor(
                {},
                ImGui::GetIO().DisplaySize,
                canvas.packed({0.10f, 0.16f, 0.30f, 1.0f}),
                canvas.packed({0.32f, 0.12f, 0.30f, 1.0f}),
                canvas.packed({0.05f, 0.24f, 0.22f, 1.0f}),
                canvas.packed({0.02f, 0.03f, 0.06f, 1.0f})
            );

            for (const auto index : std::views::iota(0, shapes)) {
                const auto step = static_cast<float>(index);
                const auto drift = std::fmod(step * 0.137f + time * 0.03f * (1.0f + std::fmod(step, 3.0f)), 1.0f);
                const ImVec2 position{size.x * drift, size.y * std::fmod(step * 0.31f, 1.0f)};
                const auto side = 40.0f + 30.0f * std::fmod(step, 4.0f);
                const ImVec4 color{0.5f + 0.5f * std::sin(step), 0.5f + 0.5f * std::sin(step * 2.1f), 0.9f, 0.85f};

                const Rounded shape{
                    .area = {
                        .position = position,
                        .size = {side * 2.0f, side},
                    },
                    .radius = side / 4.0f,
                };

                canvas.fill(shape, color);
                canvas.outline(shape, theme::grey(1.0f));
            }

            if (text) {
                constexpr std::string_view line{
                    "The quick brown fox jumps over the lazy dog  0123456789  "
                    "The quick brown fox jumps over the lazy dog  0123456789  "
                    "The quick brown fox jumps over the lazy dog  0123456789  "
                    "The quick brown fox jumps over the lazy dog  0123456789  "
                };
                const Label label{
                    .font = Font::geist_mono,
                    .size = 22.0f,
                    .color = theme::grey(1.0f, 0.8f),
                };

                for (auto row_y = 20; static_cast<float>(row_y) < size.y; row_y += 60) {
                    const auto y = static_cast<float>(row_y);
                    canvas.text({std::fmod(y * 3.0f, 200.0f) - 200.0f, y}, line, label);
                }
            }

            std::array<char, 128> toggle_buffer{};
            std::array<char, 160> hint_buffer{};
            const auto hint = format_into(
                hint_buffer,
                "{}  opens the menu",
                input::describe(toggle, toggle_buffer)
            );
            const Label label{
                .font = Font::geist,
                .size = 20.0f,
                .color = theme::accent,
            };
            const ImVec2 plate{canvas.extent(hint, label.font, label.size).x + 24.0f, 40.0f};
            const Rounded backdrop_plate{
                .area = {
                    .position = {12.0f, size.y - 52.0f},
                    .size = plate,
                },
                .radius = 8.0f,
            };

            canvas.fill(backdrop_plate, theme::surface);
            canvas.text({24.0f, size.y - 32.0f}, hint, label, {0.0f, 0.5f});
        }
    }

    Scene::Scene(config::Live<Settings>& settings)
        : settings_{settings}, menu_{std::bind_front(&Scene::root, this)}, console_{{
            .prompt = "Crystal: host>",
            .branding = "Crystal ",
            .entries = console_entries,
            .arguments = console_arguments,
            .dvar_info = console_dvar,
            .command_name = console_command,
            .append_space = [](const std::string_view command, const std::size_t arg_index) {
                return arg_index == 1uz and command == "set";
            },
            .run = [this](const CStringView line) {
                if (iequals(trimmed(line), "clear")) {
                    console_.clear();

                    return;
                }

                menu_.toast(formatted("Entered {}", line));
            },
        }} {}

    menu::Page Scene::root() {
        std::vector<menu::Row> rows{};
        rows.reserve(8uz);
        rows.push_back(menu::submenu("Controls", [this] {
            return menu::rows<Samples>(settings_);
        }));
        rows.push_back(menu::submenu("Style", [this] {
            return menu::rows<menu::Style>(settings_);
        }));
        rows.push_back(menu::submenu("Menu Keys", [this] {
            return menu::rows<menu::Controls>(settings_);
        }));
        rows.push_back(menu::submenu("Backdrop", [this] {
            return menu::rows<Backdrop>(settings_);
        }));
        rows.push_back(menu::submenu("Names", [this] {
            return menu::prefix_tree(names, [this](const std::string& name) {
                menu_.toast(formatted("Picked {}", name));
            });
        }));
        rows.emplace_back("Frame", menu::Readout{.shown = [] {
            return decimal(ImGui::GetFrameCount());
        }});
        rows.emplace_back("Toast", menu::Action{.run = [this] {
            menu_.toast("A toast, for three seconds");
        }});
        rows.emplace_back("Reset Style", menu::Action{.run = [this] {
            settings_.edit([](menu::Style& style) {
                style = {};
            });
        }});

        return {
            .title = "Host",
            .rows = std::move(rows),
        };
    }

    void Scene::frame() {
        const auto& [style, controls, backdrop] = settings_.view<menu::Style, menu::Controls, Backdrop>();

        paint_backdrop(backdrop, controls.toggle);
        menu_.frame(controls, style);
        console_.frame();
    }
}
