#include "gui/canvas.hpp"
#include "state.hpp"

namespace crystal::gui::menu {
    namespace {
        struct Brush {
            Font font;
            ImVec4 ink;
            ImVec4 accent;
            const Mode* mode;
        };

        constexpr auto width = 450.0f;
        constexpr auto padding = 4.0f;
        constexpr auto title_height = 32.0f;
        constexpr auto row_height = 25.0f;
        constexpr auto row_pitch = 28.0f;
        constexpr auto list_top = title_height + padding;
        constexpr auto row_text = 17.0f;
        constexpr auto small_text = 15.0f;
        constexpr auto inset = 15.0f;
        constexpr auto box_size = 12.0f;
        constexpr ImVec2 bar_size{100.0f, 8.0f};
        constexpr auto mark_width = 1.8f;
        constexpr auto toast_height = 30.0f;
        constexpr std::string_view caret{"_"};
        constexpr auto caret_period = 1.0;
        constexpr ImVec2 leading{0.0f, 0.5f};
        constexpr ImVec2 trailing{1.0f, 0.5f};

        constexpr Finish backdrop{
            .tint = theme::grey(0.0f, 0.7f),
            .sheen = 0.0f,
        };

        constexpr Shadow title_shadow{
            .offset = {0.0f, 1.0f},
            .blur = 3.0f,
            .opacity = 0.5f,
        };

        constexpr auto shadows = std::to_array<Shadow>({
            {
                .offset = {0.0f, 1.0f},
                .blur = 1.5f,
                .opacity = 0.25f,
            },
            {
                .offset = {0.0f, 12.0f},
                .blur = 20.0f,
                .opacity = 0.4f,
            },
        });

        constexpr auto chevron = std::to_array<ImVec2>({{-4.0f, -4.0f}, {0.0f, 0.0f}, {-4.0f, 4.0f}});
        constexpr auto tick = std::to_array<ImVec2>({{2.5f, 6.5f}, {5.0f, 9.0f}, {9.5f, 3.0f}});

        constexpr auto cross = std::to_array<std::array<ImVec2, 2>>({
            {{{3.0f, 3.0f}, {9.0f, 9.0f}}},
            {{{9.0f, 3.0f}, {3.0f, 9.0f}}},
        });

        [[nodiscard]] constexpr ImVec4 shade(const Tint& tint, const float level, const float alpha) {
            const auto& [red, green, blue] = tint;

            const auto channel = [&](const int value) {
                return std::min(static_cast<float>(value) / 255.0f * level, 1.0f);
            };

            return {channel(red), channel(green), channel(blue), alpha};
        }

        [[nodiscard]] constexpr Finish coat(const Tint& tint) {
            return {
                .tint = shade(tint, 1.0f, 0.9f),
                .sheen = 0.18f,
            };
        }

        [[nodiscard]] Rounded scroller(const float slot) {
            return {
                .area = {
                    .position = {padding, list_top + slot * row_pitch},
                    .size = {width - padding * 2.0f, row_height},
                },
                .radius = 8.0f,
            };
        }

        void paint(const Canvas& canvas, const std::string_view line, const Brush& brush, const float size = row_text) {
            const auto& [font, ink, accent, mode] = brush;
            const Label label{
                .font = font,
                .size = size,
                .color = ink,
            };
            const auto* const typing = std::get_if<Typing>(mode);

            if (typing == nullptr) {
                return canvas.text({}, line, label, trailing);
            }

            const auto lit = std::fmod(ImGui::GetTime(), caret_period) < caret_period / 2.0;
            const auto room = canvas.extent(caret, font, size).x;

            canvas.text({-room, 0.0f}, typing->text, label, trailing);
            canvas.faded(lit ? 1.0f : 0.0f).text({}, caret, label, trailing);
        }

        void paint(const Canvas&, const Action&, const Brush&) {}

        void paint(const Canvas& canvas, const Readout& readout, const Brush& brush) {
            paint(canvas, readout.shown(), brush);
        }

        void paint(const Canvas& canvas, const Submenu&, const Brush& brush) {
            canvas.stroke(chevron, brush.ink, 1.5f);
        }

        void paint(const Canvas& canvas, const Toggle& toggle, const Brush&) {
            const auto box = canvas.moved({-box_size, -box_size / 2.0f});
            const Rounded area{
                .area = {
                    .position = {},
                    .size = {box_size, box_size},
                },
                .radius = 3.0f,
            };

            box.fill(area, theme::grey(1.0f, 0.08f));
            box.outline(area, theme::grey(1.0f, 0.24f));

            if (toggle.state.get()) {
                box.stroke(tick, ImVec4{0.24f, 0.86f, 0.39f, 1.0f}, mark_width);
            } else {
                for (const auto& bar : cross) {
                    box.stroke(bar, ImVec4{0.91f, 0.25f, 0.24f, 1.0f}, mark_width);
                }
            }
        }

        void paint(const Canvas& canvas, const Slider& slider, const Brush& brush) {
            const auto& [value, range] = slider;
            const auto& [min, max, step] = range;
            const auto current = value.get();
            const auto filled = std::clamp((current - min) / (max - min), 0.0f, 1.0f);
            const auto decimals = step < 1.0f ? static_cast<int>(std::ceil(-std::log10(step))) : 0;
            const auto bar = canvas.moved({-bar_size.x, -bar_size.y / 2.0f});
            const auto capsule = bar_size.y / 2.0f;

            const Rounded track{
                .area = {
                    .position = {},
                    .size = bar_size,
                },
                .radius = capsule,
            };
            const Rounded progress{
                .area = {
                    .position = {},
                    .size = {bar_size.x * filled, bar_size.y},
                },
                .radius = capsule,
            };

            bar.fill(track, theme::grey(1.0f, 0.14f));
            bar.fill(progress, brush.accent);

            std::array<char, 32> buffer{};
            const auto [end, _] = std::format_to_n(buffer.data(), buffer.size(), "{:.{}f}", current, decimals);
            paint(bar.moved({-padding, bar_size.y / 2.0f}), {buffer.data(), end}, brush, small_text);
        }

        void paint(const Canvas& canvas, const Choice& choice, const Brush& brush) {
            std::array<char, 128> buffer{};
            const auto [end, _] = std::format_to_n(
                buffer.data(),
                buffer.size(),
                "< {} >",
                choice.options[choice.index.get()]
            );
            paint(canvas, {buffer.data(), end}, brush);
        }

        void paint(const Canvas& canvas, const Keys& keys, const Brush& brush) {
            if (std::get_if<Listening>(brush.mode)) {
                return paint(canvas, "Press a key", brush);
            }

            keys.binding.read([&](const input::Binding& binding) {
                std::array<char, 128> buffer{};
                paint(canvas, input::describe(binding, buffer), brush);
            });
        }

        void paint(const Canvas& canvas, const Text& text, const Brush& brush) {
            text.value.read([&](const std::string& value) {
                paint(canvas, value, brush);
            });
        }

        void paint_page(const State& state, const Style& style, const Canvas& canvas, const float height) {
            const auto& [source, page, place] = state.trail.back();
            const auto& rows = page.rows;
            const auto& [x, y, size, rounding, color, font, animated] = style;
            const auto middle = title_height / 2.0f;
            const auto hug = scroller(0.0f).grown(padding);
            const Rounded bar{
                .area = {
                    .position = {},
                    .size = {width, list_top + row_height / 2.0f},
                },
                .radius = static_cast<float>(rounding),
            };
            const Rect body{
                .position = {0.0f, title_height},
                .size = {width, height - title_height},
            };

            canvas.clipped(body, [&] {
                canvas.shadow(bar, title_shadow, hug);
            });

            const Label title_label{
                .font = font,
                .size = 20.0f,
                .color = theme::grey(1.0f),
            };

            canvas.glass(bar, coat(color), hug);
            canvas.text({10.0f, middle}, page.title, title_label, leading);

            if (rows.empty()) {
                return;
            }

            std::array<char, 32> position_buffer{};
            const auto [position_end, _] = std::format_to_n(
                position_buffer.data(),
                position_buffer.size(),
                "{}/{}",
                place.cursor + 1uz,
                rows.size()
            );
            const std::string_view position{position_buffer.data(), position_end};
            const auto resting = static_cast<float>(place.first);
            const auto scrolled = canvas.drifted({0.0f, (resting - state.first) * row_pitch});

            const auto visible = rows
                | std::views::enumerate
                | std::views::drop(static_cast<std::ptrdiff_t>(state.first))
                | std::views::take(visible_rows + 1uz);

            const Label position_label{
                .font = font,
                .size = small_text,
                .color = theme::grey(1.0f, 0.7f),
            };

            canvas.text({width - 10.0f, middle}, position, position_label, trailing);

            canvas.clipped(body, [&] {
                canvas.glass(scroller(state.cursor - state.first), coat(color));

                for (const auto& [index, entry] : visible) {
                    const auto& [label, control] = entry;
                    const auto slot = static_cast<float>(index);
                    const auto offset = slot - state.first;
                    const auto fade = std::min(1.0f + offset, static_cast<float>(visible_rows) - offset);
                    const auto cover = std::clamp(1.0f - std::abs(slot - state.cursor), 0.0f, 1.0f);
                    const auto center = list_top + (slot - resting) * row_pitch + row_height / 2.0f;
                    const auto row = scrolled.faded(std::clamp(fade, 0.0f, 1.0f));

                    const Brush brush{
                        .font = font,
                        .ink = theme::grey(0.6f + 0.4f * cover),
                        .accent = shade(color, 1.25f, 1.0f),
                        .mode = static_cast<std::size_t>(index) == place.cursor ? &state.mode : nullptr,
                    };

                    const Label row_label{
                        .font = font,
                        .size = row_text,
                        .color = brush.ink,
                    };

                    row.text({inset, center}, label, row_label, leading);

                    std::visit([&](const auto& held) {
                        paint(row.moved({width - inset, center}), held, brush);
                    }, control);
                }
            });
        }
    }

    void paint(const State& state, const Style& style) {
        const auto radius = static_cast<float>(style.rounding);

        const auto surface = Canvas::screen()
            .moved({static_cast<float>(style.x), static_cast<float>(style.y)})
            .scaled(static_cast<float>(style.size) / 100.0f);

        const auto listed = static_cast<float>(std::clamp(state.trail.back().page.rows.size(), 1uz, visible_rows));
        const auto height = list_top + (listed - 1.0f) * row_pitch + row_height + padding;
        const auto drop = height + padding;
        const auto rest = state.open ? drop : 0.0f;
        const auto remaining = std::min(state.toast_left / 0.5f, 1.0f);
        const auto panel = surface.drifted({(1.0f - state.presence) * 30.0f, 0.0f}).faded(state.presence);
        const auto note = surface.moved({0.0f, rest}).drifted({0.0f, drop * state.presence - rest}).faded(remaining);

        const auto panes = std::to_array<std::pair<Canvas, Rounded>>({
            {
                panel,
                {
                    .area = {
                        .position = {},
                        .size = {width, height},
                    },
                    .radius = radius,
                },
            },
            {
                note,
                {
                    .area = {
                        .position = {},
                        .size = {width, toast_height},
                    },
                    .radius = radius,
                },
            },
        });

        auto shown = panes | std::views::filter([](const auto& pane) {
            return pane.first.alpha > 0.0f;
        });

        if (not std::ranges::empty(shown)) {
            surface.capture();
        }

        for (const auto& [canvas, shape] : shown) {
            for (const auto& cast : shadows) {
                canvas.shadow(shape, cast);
            }
        }

        for (const auto& [canvas, shape] : shown) {
            canvas.glass(shape, backdrop);
        }

        if (panel.alpha > 0.0f) {
            paint_page(state, style, panel, height);
        }

        if (note.alpha > 0.0f) {
            const Label toast_label{
                .font = style.font,
                .size = row_text,
                .color = theme::grey(1.0f),
            };

            note.text({inset, toast_height / 2.0f}, state.toast, toast_label, leading);
        }
    }
}
