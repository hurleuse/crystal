#include <imgui.h>

#include "game/keys.hpp"
#include "game/markup.hpp"
#include "gui/d3d11/backend.hpp"
#include "gui/input.hpp"
#include "gui/overlay.hpp"
#include "gui/theme.hpp"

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

        struct KeyRun {
            game::KeyNum first;
            Key key;
            std::int32_t count = 1;
        };

        constexpr auto key_runs = [] {
            using enum game::KeyNum;

            return std::to_array<KeyRun>({
                {
                    .first = button_a,
                    .key = ImGuiKey_GamepadFaceDown,
                },
                {
                    .first = button_b,
                    .key = ImGuiKey_GamepadFaceRight,
                },
                {
                    .first = button_x,
                    .key = ImGuiKey_GamepadFaceLeft,
                },
                {
                    .first = button_y,
                    .key = ImGuiKey_GamepadFaceUp,
                },
                {
                    .first = button_lshldr,
                    .key = ImGuiKey_GamepadL1,
                    .count = 2,
                },
                {
                    .first = tab,
                    .key = ImGuiKey_Tab,
                },
                {
                    .first = enter,
                    .key = ImGuiKey_Enter,
                },
                {
                    .first = button_start,
                    .key = ImGuiKey_GamepadStart,
                    .count = 2,
                },
                {
                    .first = button_lstick,
                    .key = ImGuiKey_GamepadL3,
                    .count = 2,
                },
                {
                    .first = button_ltrig,
                    .key = ImGuiKey_GamepadL2,
                    .count = 2,
                },
                {
                    .first = dpad_up,
                    .key = ImGuiKey_GamepadDpadUp,
                    .count = 2,
                },
                {
                    .first = dpad_left,
                    .key = ImGuiKey_GamepadDpadLeft,
                    .count = 2,
                },
                {
                    .first = escape,
                    .key = ImGuiKey_Escape,
                },
                {
                    .first = apad_up,
                    .key = ImGuiKey_GamepadLStickUp,
                    .count = 2,
                },
                {
                    .first = apad_left,
                    .key = ImGuiKey_GamepadLStickLeft,
                    .count = 2,
                },
                {
                    .first = space,
                    .key = ImGuiKey_Space,
                },
                {
                    .first = game::KeyNum{'\''},
                    .key = ImGuiKey_Apostrophe,
                },
                {
                    .first = game::KeyNum{','},
                    .key = ImGuiKey_Comma,
                    .count = 4,
                },
                {
                    .first = game::KeyNum{'0'},
                    .key = ImGuiKey_0,
                    .count = 10,
                },
                {
                    .first = game::KeyNum{';'},
                    .key = ImGuiKey_Semicolon,
                },
                {
                    .first = game::KeyNum{'='},
                    .key = ImGuiKey_Equal,
                },
                {
                    .first = game::KeyNum{'['},
                    .key = ImGuiKey_LeftBracket,
                    .count = 3,
                },
                {
                    .first = game::KeyNum{'`'},
                    .key = ImGuiKey_GraveAccent,
                },
                {
                    .first = game::KeyNum{'a'},
                    .key = ImGuiKey_A,
                    .count = 26,
                },
                {
                    .first = game::KeyNum{'~'},
                    .key = ImGuiKey_GraveAccent,
                },
                {
                    .first = backspace,
                    .key = ImGuiKey_Backspace,
                },
                {
                    .first = command,
                    .key = ImGuiKey_LeftSuper,
                },
                {
                    .first = capslock,
                    .key = ImGuiKey_CapsLock,
                },
                {
                    .first = pause,
                    .key = ImGuiKey_Pause,
                },
                {
                    .first = up_arrow,
                    .key = ImGuiKey_UpArrow,
                    .count = 2,
                },
                {
                    .first = left_arrow,
                    .key = ImGuiKey_LeftArrow,
                    .count = 2,
                },
                {
                    .first = alt,
                    .key = ImGuiKey_LeftAlt,
                },
                {
                    .first = ctrl,
                    .key = ImGuiKey_LeftCtrl,
                },
                {
                    .first = shift,
                    .key = ImGuiKey_LeftShift,
                },
                {
                    .first = ins,
                    .key = ImGuiKey_Insert,
                    .count = 2,
                },
                {
                    .first = pgdn,
                    .key = ImGuiKey_PageDown,
                },
                {
                    .first = pgup,
                    .key = ImGuiKey_PageUp,
                },
                {
                    .first = home,
                    .key = ImGuiKey_Home,
                    .count = 2,
                },
                {
                    .first = f1,
                    .key = ImGuiKey_F1,
                    .count = 12,
                },
                {
                    .first = kp_home,
                    .key = ImGuiKey_Keypad7,
                    .count = 3,
                },
                {
                    .first = kp_left_arrow,
                    .key = ImGuiKey_Keypad4,
                    .count = 3,
                },
                {
                    .first = kp_end,
                    .key = ImGuiKey_Keypad1,
                    .count = 3,
                },
                {
                    .first = kp_enter,
                    .key = ImGuiKey_KeypadEnter,
                },
                {
                    .first = kp_ins,
                    .key = ImGuiKey_Keypad0,
                },
                {
                    .first = kp_del,
                    .key = ImGuiKey_KeypadDecimal,
                },
                {
                    .first = kp_slash,
                    .key = ImGuiKey_KeypadDivide,
                },
                {
                    .first = kp_minus,
                    .key = ImGuiKey_KeypadSubtract,
                },
                {
                    .first = kp_plus,
                    .key = ImGuiKey_KeypadAdd,
                },
                {
                    .first = kp_numlock,
                    .key = ImGuiKey_NumLock,
                },
                {
                    .first = kp_star,
                    .key = ImGuiKey_KeypadMultiply,
                },
                {
                    .first = kp_equals,
                    .key = ImGuiKey_KeypadEqual,
                },
                {
                    .first = mouse_1,
                    .key = ImGuiKey_MouseLeft,
                    .count = 5,
                },
                {
                    .first = mouse_wheel_down,
                    .key = ImGuiKey_MouseWheelY,
                },
                {
                    .first = mouse_wheel_up,
                    .key = ImGuiKey_MouseWheelY,
                },
            });
        }();

        constexpr auto keys = [] {
            std::array<Key, keys::count> table{};

            for (const auto& [first, key, count] : key_runs) {
                std::ranges::copy(
                    gui::input::key_span(key, static_cast<Key>(key + count)),
                    table.begin() + static_cast<std::ptrdiff_t>(keys::slot(first))
                );
            }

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
