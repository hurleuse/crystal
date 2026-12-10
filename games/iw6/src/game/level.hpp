#pragma once

#include <algorithm>
#include <cstddef>
#include <functional>
#include <ranges>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "core/bytes.hpp"
#include "game/dvar.hpp"
#include "game/game.hpp"
#include "game/localize.hpp"
#include "game/structs/client.hpp"
#include "game/structs/shared.hpp"

namespace crystal::level {
    struct Named {
        std::string id;
        std::string label;
    };

    [[nodiscard]] inline std::string_view map_name() {
        return dvar::get<const char*>(dvar::at("mapname"));
    }

    [[nodiscard]] inline std::string_view game_type() {
        return dvar::get<const char*>(dvar::at("g_gametype"));
    }

    inline void load_arenas() {
        game::cbuf_add_call(game::LocalClientNum::client_0, +[](game::LocalClientNum) -> void {
            game::ui_update_arenas();
        });
    }

    [[nodiscard]] inline std::ranges::view auto playable_maps() {
        return std::span{game::ui_map_list.get(), static_cast<std::size_t>(*game::ui_map_count.get())}
            | std::views::filter([](const game::MapInfo& map) {
                return map.is_aliens_map == 0 and game::sv_map_exists(map.map_load_name) != 0;
            });
    }

    [[nodiscard]] inline std::vector<Named> maps() {
        return playable_maps()
            | std::views::transform([](const game::MapInfo& map) {
                return Named{
                    .id = map.map_load_name,
                    .label = std::string{localize::text(map.map_name)},
                };
            })
            | std::ranges::to<std::vector>();
    }

    [[nodiscard]] inline std::vector<Named> game_types() {
        const auto supported = std::ranges::fold_left(
            playable_maps() | std::views::transform(&game::MapInfo::game_types),
            0u,
            std::bit_or{}
        );
        const std::span types{game::ui_game_types.get(), static_cast<std::size_t>(*game::ui_game_type_count.get())};
        std::vector<Named> named{};

        for (const auto& [index, type] : types | std::views::enumerate) {
            if (has_bit(supported, static_cast<std::size_t>(index))) {
                named.push_back({
                    .id = type.game_type,
                    .label = std::string{localize::text(type.game_type_name)},
                });
            }
        }

        return named;
    }
}
