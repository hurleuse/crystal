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

        [[nodiscard]] std::vector<gui::Run> colored_runs(const std::string_view line) {
            return markup::runs(line)
                | std::views::transform([](const markup::Run& run) {
                    const auto color = run.color.transform([](const std::size_t code) {
                        return code_colors[code];
                    });

                    return gui::Run{color, run.text};
                })
                | std::ranges::to<std::vector>();
        }

        struct KeyRun {
            game::KeyNum first;
            Key key;
            std::int32_t count = 1;
        };

        constexpr auto key_runs = [] {
            using enum game::KeyNum;

            return std::to_array<KeyRun>({
                {button_a, ImGuiKey_GamepadFaceDown},
                {button_b, ImGuiKey_GamepadFaceRight},
                {button_x, ImGuiKey_GamepadFaceLeft},
                {button_y, ImGuiKey_GamepadFaceUp},
                {button_lshldr, ImGuiKey_GamepadL1, 2},
                {tab, ImGuiKey_Tab},
                {enter, ImGuiKey_Enter},
                {button_start, ImGuiKey_GamepadStart, 2},
                {button_lstick, ImGuiKey_GamepadL3, 2},
                {button_ltrig, ImGuiKey_GamepadL2, 2},
                {dpad_up, ImGuiKey_GamepadDpadUp, 2},
                {dpad_left, ImGuiKey_GamepadDpadLeft, 2},
                {escape, ImGuiKey_Escape},
                {apad_up, ImGuiKey_GamepadLStickUp, 2},
                {apad_left, ImGuiKey_GamepadLStickLeft, 2},
                {space, ImGuiKey_Space},
                {game::KeyNum{'\''}, ImGuiKey_Apostrophe},
                {game::KeyNum{','}, ImGuiKey_Comma, 4},
                {game::KeyNum{'0'}, ImGuiKey_0, 10},
                {game::KeyNum{';'}, ImGuiKey_Semicolon},
                {game::KeyNum{'='}, ImGuiKey_Equal},
                {game::KeyNum{'['}, ImGuiKey_LeftBracket, 3},
                {game::KeyNum{'`'}, ImGuiKey_GraveAccent},
                {game::KeyNum{'a'}, ImGuiKey_A, 26},
                {game::KeyNum{'~'}, ImGuiKey_GraveAccent},
                {backspace, ImGuiKey_Backspace},
                {command, ImGuiKey_LeftSuper},
                {capslock, ImGuiKey_CapsLock},
                {pause, ImGuiKey_Pause},
                {up_arrow, ImGuiKey_UpArrow, 2},
                {left_arrow, ImGuiKey_LeftArrow, 2},
                {alt, ImGuiKey_LeftAlt},
                {ctrl, ImGuiKey_LeftCtrl},
                {shift, ImGuiKey_LeftShift},
                {ins, ImGuiKey_Insert, 2},
                {pgdn, ImGuiKey_PageDown},
                {pgup, ImGuiKey_PageUp},
                {home, ImGuiKey_Home, 2},
                {f1, ImGuiKey_F1, 12},
                {kp_home, ImGuiKey_Keypad7, 3},
                {kp_left_arrow, ImGuiKey_Keypad4, 3},
                {kp_end, ImGuiKey_Keypad1, 3},
                {kp_enter, ImGuiKey_KeypadEnter},
                {kp_ins, ImGuiKey_Keypad0},
                {kp_del, ImGuiKey_KeypadDecimal},
                {kp_slash, ImGuiKey_KeypadDivide},
                {kp_minus, ImGuiKey_KeypadSubtract},
                {kp_plus, ImGuiKey_KeypadAdd},
                {kp_numlock, ImGuiKey_NumLock},
                {kp_star, ImGuiKey_KeypadMultiply},
                {kp_equals, ImGuiKey_KeypadEqual},
                {mouse_1, ImGuiKey_MouseLeft, 5},
                {mouse_wheel_down, ImGuiKey_MouseWheelY},
                {mouse_wheel_up, ImGuiKey_MouseWheelY},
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
            static std::vector<Key> held{};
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
                    if (not withheld({client, key, down != 0})) {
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
                    if (not keys::is_gamepad(key) or not withheld({client, key, down != 0})) {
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
