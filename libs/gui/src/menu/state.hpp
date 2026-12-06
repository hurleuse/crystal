#pragma once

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

    struct State {
        std::vector<Level> trail;
        bool open{};
        bool refresh_requested{};
        std::map<std::vector<std::size_t>, Place> remembered{};
        Mode mode{};
        float presence{};
        float cursor{};
        float first{};
        std::string toast{};
        float toast_left{};
        Mailbox<std::string> toasts{};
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

    static_assert(moved({0uz, 0uz}, 12uz, -1) == Place{11uz, 4uz});
    static_assert(moved({7uz, 0uz}, 12uz, 1) == Place{8uz, 1uz} and moved({4uz, 4uz}, 12uz, -1) == Place{3uz, 3uz});
    static_assert(moved({2uz, 0uz}, 3uz, 1) == Place{0uz, 0uz} and moved({9uz, 5uz}, 3uz, 0) == Place{2uz, 0uz});
    static_assert(moved({8uz, 4uz}, 9uz, 0) == Place{8uz, 1uz} and moved({11uz, 4uz}, 10uz, 1) == Place{0uz, 0uz});
    static_assert(moved({3uz, 1uz}, 0uz, 1) == Place{3uz, 1uz} and moved({11uz, 4uz}, 12uz, 1) == Place{0uz, 0uz});

    void paint(const State& state, const Style& style);
}
