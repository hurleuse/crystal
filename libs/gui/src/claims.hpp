#pragma once

#include "gui/input.hpp"

namespace crystal::gui::input {
    using ClaimedChord = std::inplace_vector<Key, 8>;

    struct Claims {
        bool everything;
        std::vector<ClaimedChord> chords;

        void clear() {
            everything = false;
            chords.clear();
        }
    };

    struct KeyEvent {
        Key key;
        bool down;
    };

    struct WheelEvent {
        float steps;
    };

    struct CharEvent {
        wchar_t unit;
    };

    using Event = std::variant<KeyEvent, WheelEvent, CharEvent>;

    [[nodiscard]] constexpr bool withholds(const Claims& claimed, const Key key, const std::span<const Key> held) {
        return claimed.everything or std::ranges::any_of(claimed.chords, [&](const ClaimedChord& chord) {
            return std::ranges::contains(chord, key) and std::ranges::all_of(chord, [&](const Key part) {
                return std::ranges::contains(held, part);
            });
        });
    }

    static_assert([](const Claims& chorded) {
        const std::array both{ImGuiKey_GamepadL2, ImGuiKey_GamepadR3};

        return withholds(chorded, ImGuiKey_GamepadR3, both)
            and not withholds(chorded, ImGuiKey_GamepadR3, std::span{both}.last(1uz))
            and not withholds(chorded, ImGuiKey_A, both)
            and withholds(chorded, ImGuiKey_Insert, std::array{ImGuiKey_Insert});
    }({
        .everything = false,
        .chords = {ClaimedChord{ImGuiKey_GamepadL2, ImGuiKey_GamepadR3}, ClaimedChord{ImGuiKey_Insert}},
    }));

    static_assert(withholds(
        {
            .everything = true,
            .chords = {},
        },
        ImGuiKey_A,
        {}
    ));

    // What the frame being painted claims, and what the last frame claimed, for the threads that feed input.
    inline Claims claims{};
    inline Guarded<Claims> enforced{};
    inline std::atomic<bool> enforced_everything{false};

    // Input for the next frame.
    inline Mailbox<Event> pending{};

    void drain_pending(ImGuiIO& io);
}
