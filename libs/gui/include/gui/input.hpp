#pragma once

#include <imgui.h>
#include <inplace_vector>
#include <optional>
#include <ranges>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "core/error.hpp"
#include "core/ranges.hpp"

namespace crystal::gui::input {
    using Key = ImGuiKey;
    using Chord = std::vector<Key>;
    using Binding = std::vector<Chord>;

    inline const Binding cancel{{ImGuiKey_Escape}};
    inline const Binding confirm{{ImGuiKey_Enter}, {ImGuiKey_KeypadEnter}};

    [[nodiscard]] constexpr bool on_gamepad(const Key key) {
        return between(key, ImGuiKey_GamepadStart, ImGuiKey_GamepadRStickDown);
    }

    [[nodiscard]] constexpr bool on_mouse(const Key key) {
        return between(key, ImGuiKey_MouseLeft, ImGuiKey_MouseX2);
    }

    [[nodiscard]] constexpr int axis(const bool negative, const bool positive) {
        return int{positive} - int{negative};
    }

    [[nodiscard]] constexpr std::ranges::view auto key_span(const Key first, const Key last) {
        return std::views::iota(std::to_underlying(first), std::to_underlying(last))
            | std::views::transform([](const int value) {
                return static_cast<Key>(value);
            });
    }

    [[nodiscard]] std::optional<Key> key_named(std::string_view name);
    [[nodiscard]] std::string_view describe(const Binding& binding, std::span<char> buffer);
    [[nodiscard]] std::string described(const Binding& binding);

    // What the frame being painted sees.
    [[nodiscard]] bool pressed(Key key, bool repeat = false);
    [[nodiscard]] bool pressed(const Binding& binding, bool repeat = false);
    [[nodiscard]] bool pressed_on_gamepad(const Binding& binding);
    [[nodiscard]] std::inplace_vector<Key, 16> newly_pressed();
    [[nodiscard]] std::inplace_vector<char, 32> typed();

    // Claims a binding for the overlay, so its keys are kept from the game, and tells whether it was pressed.
    [[nodiscard]] bool take(Key key, bool repeat = false);
    [[nodiscard]] bool take(const Binding& binding, bool repeat = false);

    // Claims every key, the mouse and the text that is typed, and shows a cursor.
    void take_everything();

    // For the threads that feed input: whether the last frame claimed a key, held being every key that is down, and
    // whether it claimed everything.
    [[nodiscard]] bool claimed(Key key, std::span<const Key> held);
    [[nodiscard]] bool claimed_everything();

    // Input for the next frame, from any thread. A mouse button and a modifier are keys like any other.
    void post_key(Key key, bool down);
    void post_wheel(float steps);
    void post_character(wchar_t unit);
}
