#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <ranges>
#include <string>
#include <vector>

#include "component/component.hpp"
#include "core/lockable.hpp"
#include "core/text.hpp"
#include "game/game.hpp"
#include "game/structs/shared.hpp"

namespace crystal::keys {
    struct Event {
        std::int32_t client;
        game::KeyNum key;
        bool down;
    };

    using Listener = bool (*)(Event);

    inline constexpr auto count = 256;
    inline constexpr std::int32_t local_client{};

    inline std::vector<Listener> listeners{};

    inline constexpr Lockable bindings_lock{
        .enter = [] {
            game::sys_enter_critical_section(game::CriticalSection::key_bindings);
        },
        .leave = [] {
            game::sys_leave_critical_section(game::CriticalSection::key_bindings);
        },
    };

    inline bool notify(const Event event) {
        return std::ranges::fold_left(listeners, false, [event](const bool taken, const Listener listener) {
            return listener(event) or taken;
        });
    }

    [[nodiscard]] constexpr std::ranges::view auto all() {
        return std::views::iota(0, count) | std::views::transform([](const std::int32_t number) {
            return game::KeyNum{number};
        });
    }

    [[nodiscard]] constexpr std::size_t slot(const game::KeyNum key) {
        return static_cast<std::size_t>(key);
    }

    [[nodiscard]] inline bool is_gamepad(const game::KeyNum key) {
        return game::key_is_valid_game_pad_char(key);
    }

    [[nodiscard]] inline std::optional<game::KeyNum> parse(const char* const name) {
        const auto number = game::key_string_to_keynum(name);

        return number == -1 ? std::nullopt : std::optional{game::KeyNum{ascii_lower(number)}};
    }

    [[nodiscard]] inline std::string name(const game::KeyNum key) {
        return game::key_keynum_to_string(key, 0, 0);
    }
}

namespace crystal::facets {
    struct Keys : component::AppendedTo<keys::listeners> {};
}
