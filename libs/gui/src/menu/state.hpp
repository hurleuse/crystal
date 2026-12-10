#pragma once

#include <algorithm>
#include <cstddef>
#include <functional>
#include <inplace_vector>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

#include "core/mailbox.hpp"
#include "gui/menu/menu.hpp"

namespace crystal::gui::menu {
    inline constexpr auto visible_rows = 8uz;

    struct Place {
        std::size_t cursor;
        std::size_t first;

        [[nodiscard]] constexpr bool operator==(const Place&) const = default;
    };

    struct Level {
        Source source;
        Page page{};
        Place place;
    };

    struct Browsing {};

    struct Listening {
        input::Chord pressed{};
        Bound<input::Binding> binding;
    };

    struct Typing {
        std::string text{};
        std::size_t limit;
        std::function<void(std::string)> accept;
        bool (*admits)(std::string_view) = [](std::string_view) {
            return true;
        };
    };

    using Mode = std::variant<Browsing, Listening, Typing>;

    using Route = std::inplace_vector<std::size_t, 8>;

    struct State {
        std::vector<Level> trail;
        bool open{};
        bool refresh_requested{};
        std::vector<std::pair<Route, Place>> remembered{};
        Mode mode{};
        float presence{};
        float cursor{};
        float first{};
        std::string toast{};
        float toast_left{};
        Mailbox<std::string> toasts{};
        std::vector<std::string> incoming_toasts{};
    };

    [[nodiscard]] constexpr Place moved(const Place place, const std::size_t count, const std::ptrdiff_t steps) {
        if (count == 0uz) {
            return place;
        }

        const auto held = static_cast<std::ptrdiff_t>(std::min(place.cursor, count - 1uz) + count);
        const auto cursor = static_cast<std::size_t>(held + steps) % count;
        const auto lowest = cursor + 1uz - std::min(cursor + 1uz, visible_rows);
        const auto highest = std::min(cursor, count - std::min(count, visible_rows));

        return {
            .cursor = cursor,
            .first = std::clamp(place.first, lowest, highest),
        };
    }

    [[nodiscard]] constexpr Place place(const std::size_t cursor, const std::size_t first) {
        return {
            .cursor = cursor,
            .first = first,
        };
    }

    static_assert(moved(place(0uz, 0uz), 12uz, -1) == place(11uz, 4uz));
    static_assert(moved(place(7uz, 0uz), 12uz, 1) == place(8uz, 1uz) and moved(place(4uz, 4uz), 12uz, -1) == place(3uz, 3uz));
    static_assert(moved(place(2uz, 0uz), 3uz, 1) == place(0uz, 0uz) and moved(place(9uz, 5uz), 3uz, 0) == place(2uz, 0uz));
    static_assert(moved(place(8uz, 4uz), 9uz, 0) == place(8uz, 1uz) and moved(place(11uz, 4uz), 10uz, 1) == place(0uz, 0uz));
    static_assert(moved(place(3uz, 1uz), 0uz, 1) == place(3uz, 1uz) and moved(place(11uz, 4uz), 12uz, 1) == place(0uz, 0uz));

    void paint(const State& state, const Style& style);
}
