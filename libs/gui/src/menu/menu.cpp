#include <algorithm>
#include <cmath>
#include <imgui.h>
#include <memory>
#include <ranges>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include "core/ranges.hpp"
#include "core/text.hpp"
#include "state.hpp"

namespace crystal::gui::menu {
    namespace {
        [[nodiscard]] constexpr float approached(const float current, const float target, const float rate) {
            const auto next = current + (target - current) * rate;

            return std::abs(target - next) < 0.002f ? target : next;
        }

        void refresh(State& state) {
            state.refresh_requested = false;
            auto& [source, page, place] = state.trail.back();
            page = source();
            place = moved(place, page.rows.size(), 0);
            state.cursor = static_cast<float>(place.cursor);
            state.first = static_cast<float>(place.first);
        }

        void refresh_if_requested(State& state) {
            if (state.refresh_requested and state.open and std::holds_alternative<Browsing>(state.mode)) {
                refresh(state);
            }
        }

        [[nodiscard]] Route route(const State& state) {
            Route path{};

            for (const auto& level : state.trail | std::views::take(Route::capacity())) {
                path.push_back(level.place.cursor);
            }

            return path;
        }

        [[nodiscard]] Place remembered_place(const State& state, const Route& path) {
            return (state.remembered | find(path, &std::pair<Route, Place>::first))
                .transform(&std::pair<Route, Place>::second)
                .value_or(Place{});
        }

        void remember(State& state, const Route& path, const Place place) {
            if (const auto existing = std::ranges::find(state.remembered, path, &std::pair<Route, Place>::first);
                existing != state.remembered.end()) {
                existing->second = place;
            } else {
                state.remembered.emplace_back(path, place);
            }
        }

        void leave(State& state) {
            state.open = state.trail.size() > 1uz;

            if (not state.open) {
                return;
            }

            const auto place = state.trail.back().place;
            state.trail.pop_back();
            remember(state, route(state), place);
            refresh(state);
        }

        void adjust(const Slider& slider, const int direction) {
            const auto& [value, range] = slider;
            const auto& [min, max, step] = range;

            value.set(std::clamp(value.get() + static_cast<float>(direction) * step, min, max));
        }

        void adjust(const Choice& choice, const int direction) {
            const auto count = choice.options.size();
            if (count == 0uz) {
                return;
            }

            const auto index = choice.index.get();
            if (index >= count) {
                choice.index.set(direction < 0 ? count - 1uz : 0uz);

                return;
            }

            const Place current{
                .cursor = index,
                .first = 0uz,
            };

            choice.index.set(moved(current, count, direction).cursor);
        }

        void select(const Action& action, State& state) {
            action.run();
            state.refresh_requested = true;
        }

        void select(const Submenu& submenu, State& state) {
            state.trail.push_back({
                .source = submenu.open,
                .place = remembered_place(state, route(state)),
            });
            state.refresh_requested = true;
        }

        void select(const Toggle& toggle, State&) {
            toggle.state.set(not toggle.state.get());
        }

        void select(const Slider& slider, State& state) {
            state.mode = Typing{
                .limit = 12uz,
                .accept = [set = slider.value.set, range = slider.range](const std::string& text) {
                    if (const auto entered = from_decimal<float>(text)) {
                        set(std::clamp(*entered, range.min, range.max));
                    }
                },
                .admits = begins_decimal<float>,
            };
        }

        void select(const Readout& readout, State& state) {
            select(readout.action, state);
        }

        void select(const Choice& choice, State& state) {
            if (choice.action.run) {
                select(choice.action, state);
            } else {
                adjust(choice, 1);
            }
        }

        void select(const Keys& keys, State& state) {
            state.mode = Listening{
                .binding = {
                    .get = keys.binding.get,
                    .set = keys.binding.set,
                },
            };
        }

        void select(const Text& text, State& state) {
            const auto& [value, limit] = text;

            state.mode = Typing{
                .text = value.get(),
                .limit = limit,
                .accept = value.set,
            };
        }

        void step(Listening& listening, State& state, const Controls&) {
            auto& [chord, target] = listening;
            input::take_everything();

            if (input::pressed(input::cancel)) {
                state.mode = Browsing{};

                return;
            }

            if (std::ranges::all_of(chord, ImGui::IsKeyDown)) {
                for (const auto key : input::newly_pressed()) {
                    if (not std::ranges::contains(chord, key)
                        and (chord.empty() or input::on_gamepad(chord.front()) == input::on_gamepad(key))) {
                        chord.push_back(key);
                    }
                }

                return;
            }

            auto binding = target.get();

            std::erase_if(binding, [&](const input::Chord& other) {
                return other.empty() or input::on_gamepad(other.front()) == input::on_gamepad(chord.front());
            });

            binding.push_back(std::move(chord));
            target.set(std::move(binding));
            state.mode = Browsing{};
        }

        void step(Typing& typing, State& state, const Controls& controls) {
            auto& [text, limit, accept, admits] = typing;
            input::take_everything();

            if (input::pressed(input::cancel) or input::pressed_on_gamepad(controls.back)) {
                state.mode = Browsing{};

                return;
            }

            if (input::pressed(input::confirm) or input::pressed_on_gamepad(controls.select)) {
                accept(std::move(text));
                state.mode = Browsing{};

                return;
            }

            if (ImGui::IsKeyPressed(ImGuiKey_Backspace) and not text.empty()) {
                text.pop_back();
            }

            for (const auto next : input::typed()) {
                if (text.size() < limit) {
                    text.push_back(next);

                    if (not admits(text)) {
                        text.pop_back();
                    }
                }
            }
        }

        void step(Browsing, State& state, const Controls& controls) {
            if (input::take(controls.toggle)) {
                state.open = not state.open;
                refresh(state);

                return;
            }

            if (not state.open) {
                return;
            }

            const auto vertical = input::axis(input::take(controls.up, true), input::take(controls.down, true));
            const auto horizontal = input::axis(input::take(controls.left, true), input::take(controls.right, true));
            const auto selected = input::take(controls.select);

            if (input::take(controls.back)) {
                return leave(state);
            }

            auto& [source, page, place] = state.trail.back();

            if (page.rows.empty()) {
                return;
            }

            place = moved(place, page.rows.size(), vertical);

            std::visit([&](const auto& held) {
                if constexpr (requires { adjust(held, horizontal); }) {
                    if (horizontal != 0) {
                        adjust(held, horizontal);
                        state.refresh_requested |= page.edits_change_rows;
                    }
                }

                if (selected) {
                    state.refresh_requested |= page.edits_change_rows;
                    select(held, state);
                }
            }, page.rows[place.cursor].control);
        }

        void animate(State& state, const bool animated, const float elapsed) {
            const auto& [cursor, first] = state.trail.back().place;
            const auto rate = animated ? std::min(elapsed * 14.0f, 1.0f) : 1.0f;

            state.presence = approached(state.presence, state.open ? 1.0f : 0.0f, rate);
            state.cursor = approached(state.cursor, static_cast<float>(cursor), rate);
            state.first = approached(state.first, static_cast<float>(first), rate);

            state.toast_left -= elapsed;

            state.toasts.collect(state.incoming_toasts);

            for (auto& text : state.incoming_toasts) {
                state.toast = std::move(text);
                state.toast_left = 3.0f;
            }

            state.incoming_toasts.clear();
        }
    }

    Menu::Menu(Source root) : state_{std::make_unique<State>()} {
        state_->trail.push_back({
            .source = std::move(root),
            .place = {},
        });
    }

    Menu::~Menu() = default;

    void Menu::frame(const Controls& controls, const Style& style, const bool changed) {
        auto& state = *state_;
        state.refresh_requested |= changed and state.trail.back().page.edits_change_rows;
        refresh_if_requested(state);

        std::visit([&](auto& mode) {
            step(mode, state, controls);
        }, state.mode);

        refresh_if_requested(state);
        animate(state, style.animated, ImGui::GetIO().DeltaTime);
        paint(state, style);
    }

    void Menu::toast(std::string text) {
        state_->toasts.post(std::move(text));
    }
}
