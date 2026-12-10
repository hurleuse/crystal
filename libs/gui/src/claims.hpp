#pragma once

#include <algorithm>
#include <array>
#include <atomic>
#include <cstddef>
#include <imgui.h>
#include <span>
#include <variant>
#include <vector>

#include "core/guarded.hpp"
#include "core/mailbox.hpp"
#include "gui/input.hpp"

namespace crystal::gui::input {
    struct Claims {
        bool everything;
        std::vector<Key> keys;
        std::vector<std::size_t> chord_sizes;

        constexpr void add(const std::span<const Key> chord) {
            keys.append_range(chord);
            chord_sizes.push_back(chord.size());
        }

        void clear() {
            everything = false;
            keys.clear();
            chord_sizes.clear();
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
        if (claimed.everything) {
            return true;
        }

        std::span remaining{claimed.keys};

        for (const auto size : claimed.chord_sizes) {
            const auto chord = remaining.first(size);

            if (std::ranges::contains(chord, key) and std::ranges::all_of(chord, [&](const Key part) {
                return std::ranges::contains(held, part);
            })) {
                return true;
            }

            remaining = remaining.subspan(size);
        }

        return false;
    }

    static_assert([] {
        constexpr std::array chord{
            ImGuiKey_A, ImGuiKey_B, ImGuiKey_C, ImGuiKey_D, ImGuiKey_E, ImGuiKey_F, ImGuiKey_G, ImGuiKey_H, ImGuiKey_I,
        };
        Claims claimed{};
        claimed.add(chord);
        claimed.add(std::array{ImGuiKey_Insert});

        return withholds(claimed, ImGuiKey_I, chord)
            and not withholds(claimed, ImGuiKey_A, std::span{chord}.first<8>())
            and not withholds(claimed, ImGuiKey_Insert, chord)
            and withholds(claimed, ImGuiKey_Insert, std::array{ImGuiKey_Insert});
    }());

    // What the frame being painted claims, and what the last frame claimed, for the threads that feed input.
    inline Claims claims{};
    inline Guarded<Claims> enforced{};
    inline std::atomic<bool> enforced_everything{false};

    // Input for the next frame.
    inline Mailbox<Event> pending{};

    void drain_pending(ImGuiIO& io, bool focused);
    void reset_pending();
}
