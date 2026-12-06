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

        [[nodiscard]] std::vector<std::size_t> route(const State& state) {
            return state.trail
                | std::views::transform(&Level::place)
                | std::views::transform(&Place::cursor)
                | std::ranges::to<std::vector>();
        }

        void leave(State& state) {
            state.open = state.trail.size() > 1uz;

            if (not state.open) {
                return;
            }

            const auto place = state.trail.back().place;
            state.trail.pop_back();
            state.remembered.insert_or_assign(route(state), place);
            refresh(state);
        }

        void adjust(const Slider& slider, const int direction) {
            const auto& [value, range] = slider;
            const auto& [min, max, step] = range;

            value.set(std::clamp(value.get() + static_cast<float>(direction) * step, min, max));
        }

        void adjust(const Choice& choice, const int direction) {
            choice.index.set(moved({choice.index.get(), 0uz}, choice.options.size(), direction).cursor);
        }

        void select(const Action& action, State& state) {
            action.run();
            state.refresh_requested = true;
        }

        void select(const Submenu& submenu, State& state) {
            state.trail.push_back({
                .source = submenu.open,
                .place = state.remembered[route(state)],
            });
            state.refresh_requested = true;
        }

        void select(const Toggle& toggle, State&) {
            toggle.state.set(not toggle.state.get());
        }

        void select(const Slider& slider, State& state) {
            state.mode = Typing{
                .limit = 12uz,
                .accept = [slider](const std::string& text) {
                    const auto& [value, range] = slider;

                    if (const auto entered = from_decimal<float>(text)) {
                        value.set(std::clamp(*entered, range.min, range.max));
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
            state.mode = Listening{.binding = keys.binding};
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

            chord.append_range(input::newly_pressed());

            if (std::ranges::all_of(chord, ImGui::IsKeyDown)) {
                return;
            }

            auto binding = target.get();

            std::erase_if(binding, [&](const input::Chord& other) {
                return other.empty() or input::on_gamepad(other.front()) == input::on_gamepad(chord.front());
            });

            binding.push_back(chord);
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
                if (text.size() < limit and admits(text + next)) {
                    text.push_back(next);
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

            for (auto& text : state.toasts.collect()) {
                state.toast = std::move(text);
                state.toast_left = 3.0f;
            }
        }
    }

    Menu::Menu(Source root) : state_{std::make_unique<State>(std::vector<Level>{{std::move(root), {}, {}}})} {}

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
