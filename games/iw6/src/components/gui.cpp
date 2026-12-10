#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <imgui.h>
#include <inplace_vector>
#include <optional>
#include <string_view>
#include <utility>
#include <vector>
#include <windows.h>

#include "component/component.hpp"
#include "game/game.hpp"
#include "game/keys.hpp"
#include "game/markup.hpp"
#include "game/structs/shared.hpp"
#include "gui/d3d11/api.hpp"
#include "gui/d3d11/backend.hpp"
#include "gui/input.hpp"
#include "gui/overlay.hpp"
#include "gui/theme.hpp"
#include "plan.hpp"

namespace crystal {
    namespace {
        using gui::input::Key;

        constexpr auto code_colors = std::to_array<ImVec4>({
            {0.00f, 0.00f, 0.00f, 1.00f},
            gui::theme::red,
            {0.45f, 0.90f, 0.45f, 1.00f},
            gui::theme::yellow,
            {0.40f, 0.55f, 1.00f, 1.00f},
            {0.40f, 0.90f, 1.00f, 1.00f},
            {1.00f, 0.50f, 0.90f, 1.00f},
            gui::theme::text,
            gui::theme::muted,
            gui::theme::muted,
        });

        void colored_runs(const std::string_view line, const std::function_ref<void(gui::Run)> emit) {
            markup::for_each_run(line, [emit](const markup::Run run) {
                const auto color = run.color.transform([](const std::size_t code) {
                    return code_colors[code];
                });

                emit({
                    .color = color,
                    .text = run.text,
                });
            });
        }

        constexpr auto keys = [] {
            using enum game::KeyNum;

            std::array<Key, keys::count> table{};
            const auto map = [&](const game::KeyNum first, const Key key, const int count = 1) {
                std::ranges::copy(
                    gui::input::key_span(key, static_cast<Key>(key + count)),
                    table.begin() + static_cast<std::ptrdiff_t>(keys::slot(first))
                );
            };

            map(button_a, ImGuiKey_GamepadFaceDown);
            map(button_b, ImGuiKey_GamepadFaceRight);
            map(button_x, ImGuiKey_GamepadFaceLeft);
            map(button_y, ImGuiKey_GamepadFaceUp);
            map(button_lshldr, ImGuiKey_GamepadL1, 2);
            map(tab, ImGuiKey_Tab);
            map(enter, ImGuiKey_Enter);
            map(button_start, ImGuiKey_GamepadStart, 2);
            map(button_lstick, ImGuiKey_GamepadL3, 2);
            map(button_ltrig, ImGuiKey_GamepadL2, 2);
            map(dpad_up, ImGuiKey_GamepadDpadUp, 2);
            map(dpad_left, ImGuiKey_GamepadDpadLeft, 2);
            map(escape, ImGuiKey_Escape);
            map(apad_up, ImGuiKey_GamepadLStickUp, 2);
            map(apad_left, ImGuiKey_GamepadLStickLeft, 2);
            map(space, ImGuiKey_Space);
            map(game::KeyNum{'\''}, ImGuiKey_Apostrophe);
            map(game::KeyNum{','}, ImGuiKey_Comma, 4);
            map(game::KeyNum{'0'}, ImGuiKey_0, 10);
            map(game::KeyNum{';'}, ImGuiKey_Semicolon);
            map(game::KeyNum{'='}, ImGuiKey_Equal);
            map(game::KeyNum{'['}, ImGuiKey_LeftBracket, 3);
            map(game::KeyNum{'`'}, ImGuiKey_GraveAccent);
            map(game::KeyNum{'a'}, ImGuiKey_A, 26);
            map(game::KeyNum{'~'}, ImGuiKey_GraveAccent);
            map(backspace, ImGuiKey_Backspace);
            map(command, ImGuiKey_LeftSuper);
            map(capslock, ImGuiKey_CapsLock);
            map(pause, ImGuiKey_Pause);
            map(up_arrow, ImGuiKey_UpArrow, 2);
            map(left_arrow, ImGuiKey_LeftArrow, 2);
            map(alt, ImGuiKey_LeftAlt);
            map(ctrl, ImGuiKey_LeftCtrl);
            map(shift, ImGuiKey_LeftShift);
            map(ins, ImGuiKey_Insert, 2);
            map(pgdn, ImGuiKey_PageDown);
            map(pgup, ImGuiKey_PageUp);
            map(home, ImGuiKey_Home, 2);
            map(f1, ImGuiKey_F1, 12);
            map(kp_home, ImGuiKey_Keypad7, 3);
            map(kp_left_arrow, ImGuiKey_Keypad4, 3);
            map(kp_end, ImGuiKey_Keypad1, 3);
            map(kp_enter, ImGuiKey_KeypadEnter);
            map(kp_ins, ImGuiKey_Keypad0);
            map(kp_del, ImGuiKey_KeypadDecimal);
            map(kp_slash, ImGuiKey_KeypadDivide);
            map(kp_minus, ImGuiKey_KeypadSubtract);
            map(kp_plus, ImGuiKey_KeypadAdd);
            map(kp_numlock, ImGuiKey_NumLock);
            map(kp_star, ImGuiKey_KeypadMultiply);
            map(kp_equals, ImGuiKey_KeypadEqual);
            map(mouse_1, ImGuiKey_MouseLeft, 5);
            map(mouse_wheel_down, ImGuiKey_MouseWheelY);
            map(mouse_wheel_up, ImGuiKey_MouseWheelY);

            return table;
        }();

        [[nodiscard]] constexpr Key mapped(const game::KeyNum source) {
            return keys[keys::slot(source)];
        }

        static_assert(mapped(game::KeyNum::f12) == ImGuiKey_F12 and mapped(game::KeyNum{'z'}) == ImGuiKey_Z);
        static_assert(mapped(game::KeyNum::mouse_5) == ImGuiKey_MouseX2 and mapped(game::KeyNum{'9'}) == ImGuiKey_9);
        static_assert(mapped(game::KeyNum::kp_pgdn) == ImGuiKey_Keypad3 and mapped(game::KeyNum{128}) == ImGuiKey_None);
        static_assert(mapped(game::KeyNum::button_rtrig) == ImGuiKey_GamepadR2);
        static_assert(mapped(game::KeyNum::right_arrow) == ImGuiKey_RightArrow);

        [[nodiscard]] bool withheld(const keys::Event event) {
            static std::inplace_vector<Key, keys::count> held{};
            static std::array<bool, keys::count> relayed{};
            const auto& [_, source, down] = event;
            const auto key = mapped(source);
            auto& relaying = relayed[keys::slot(source)];

            if (key != ImGuiKey_MouseWheelY) {
                gui::input::post_key(key, down);
            } else if (down) {
                gui::input::post_wheel(source == game::KeyNum::mouse_wheel_up ? 1.0f : -1.0f);
            }

            std::erase(held, key);

            if (not down) {
                keys::notify(event);

                return not std::exchange(relaying, false);
            }

            held.push_back(key);

            const auto taken = gui::input::claimed(key, held) or keys::notify(event);

            relaying = relaying or not taken;

            return taken;
        }

        struct Overlay {
            gui::Context context{colored_runs};
            gui::d3d11::Backend backend;

            Overlay(ID3D11Device& device, ID3D11DeviceContext& immediate) : backend{device, immediate} {}
        };

        std::optional<Overlay> overlay{};

        void render() {
            const auto& [window, swap_chain, depth_stencil, width, height]
                = game::dx_windows.get()[*game::dx_target_window_index.get()];

            if (not overlay) {
                overlay.emplace(**game::dx_device.get(), **game::dx_context.get());
            }

            POINT cursor{};
            ::GetCursorPos(&cursor);
            ::ScreenToClient(window, &cursor);

            const gui::Frame frame{
                .size = {static_cast<float>(width), static_cast<float>(height)},
                .cursor = {static_cast<float>(cursor.x), static_cast<float>(cursor.y)},
                .focused = ::GetForegroundWindow() == window,
            };

            overlay->backend.target(*swap_chain);

            overlay->context.present(overlay->backend, frame, [] {
                component::run(Stage::draw);
            });
        }

        struct Gui : Component<Gui> {
            struct Hooks {
                static void rb_swap_buffers(const auto next) {
                    game::r_acquire_device_lock();
                    render();
                    game::r_release_device_lock();
                    next();
                }

                static void r_shutdown(const auto next, const std::int32_t destroy_window, auto) {
                    next();

                    if (destroy_window != 0) {
                        overlay.reset();
                    }
                }

                static void cl_key_event(
                    const auto next,
                    const std::int32_t client,
                    const game::KeyNum key,
                    const std::int32_t down,
                    auto
                ) {
                    const keys::Event event{
                        .client = client,
                        .key = key,
                        .down = down != 0,
                    };

                    if (not withheld(event)) {
                        next();
                    }
                }

                static void cl_gamepad_button_event(
                    const auto next,
                    const std::int32_t client,
                    auto,
                    const game::KeyNum key,
                    const std::int32_t down,
                    auto
                ) {
                    const keys::Event event{
                        .client = client,
                        .key = key,
                        .down = down != 0,
                    };

                    if (not keys::is_gamepad(key) or not withheld(event)) {
                        next();
                    }
                }

                static void cl_char_event(const auto next, auto, const std::int32_t character) {
                    const auto unit = static_cast<char>(character);
                    wchar_t wide{};

                    ::MultiByteToWideChar(CP_ACP, 0, &unit, 1, &wide, 1);
                    gui::input::post_character(wide);

                    if (not gui::input::claimed_everything()) {
                        next();
                    }
                }

                static std::int32_t cl_mouse_event(const auto next) {
                    return gui::input::claimed_everything() ? 0 : next();
                }
            };
        };
    }
}
