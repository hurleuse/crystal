#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <ranges>
#include <span>
#include <string>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

#include "core/bytes.hpp"
#include "core/ranges.hpp"
#include "core/reflect.hpp"
#include "core/text.hpp"
#include "game/game.hpp"
#include "game/localize.hpp"
#include "game/player.hpp"
#include "game/string_table.hpp"
#include "game/structs/assets.hpp"
#include "game/structs/client.hpp"
#include "game/structs/shared.hpp"

namespace crystal::weapon {
    struct Slot {
        game::WeaponAttachment** game::WeaponCompleteDef::* list;
        std::size_t count;
        BitField bits;
        std::optional<std::string_view> title{};
    };

    struct Category {
        std::string_view kind;
        const char* caption;
        bool primary;
        bool camos;
    };

    struct Listing {
        std::string_view reference;
        const char* name;
    };

    using Attachments = std::span<game::WeaponAttachment* const>;

    inline constexpr string_table::Keyed stats_table{
        .table = "mp/statstable.csv",
        .key = 4,
    };

    inline constexpr string_table::Keyed camo_table{
        .table = "mp/camotable.csv",
        .key = 1,
    };

    inline constexpr auto missing = "No Weapon";
    inline constexpr auto class_column = 2;
    inline constexpr auto display_name_column = 3;
    inline constexpr auto camo_name_column = 2;
    inline constexpr auto camo_number_column = 4;
    inline constexpr auto hands = reflect::enumerators<game::PlayerHandIndex>
        | std::views::take(std::extent_v<decltype(game::PlayerState::weap_state)>);

    inline constexpr auto categories = std::to_array<Category>({
        {
            .kind = "weapon_assault",
            .caption = "LUA_MENU_WEAPTYPE_AR",
            .primary = true,
            .camos = true,
        },
        {
            .kind = "weapon_smg",
            .caption = "LUA_MENU_WEAPTYPE_SMG",
            .primary = true,
            .camos = true,
        },
        {
            .kind = "weapon_lmg",
            .caption = "LUA_MENU_WEAPTYPE_LMG",
            .primary = true,
            .camos = true,
        },
        {
            .kind = "weapon_dmr",
            .caption = "LUA_MENU_WEAPTYPE_DMR",
            .primary = true,
            .camos = true,
        },
        {
            .kind = "weapon_sniper",
            .caption = "LUA_MENU_WEAPTYPE_SNIPER",
            .primary = true,
            .camos = true,
        },
        {
            .kind = "weapon_shotgun",
            .caption = "LUA_MENU_WEAPTYPE_SHOTGUN",
            .primary = true,
            .camos = true,
        },
        {
            .kind = "weapon_riot",
            .caption = "LUA_MENU_WEAPTYPE_RIOT",
            .primary = true,
            .camos = false,
        },
        {
            .kind = "weapon_pistol",
            .caption = "LUA_MENU_WEAPTYPE_HANDGUNS",
            .primary = false,
            .camos = false,
        },
        {
            .kind = "weapon_projectile",
            .caption = "LUA_MENU_WEAPTYPE_LAUNCHERS",
            .primary = false,
            .camos = false,
        },
    });

    inline constexpr auto camo_bits = bit_field(^^game::WeaponFields::weapon_variation);
    inline constexpr auto other_bits = bit_field(^^game::WeaponFields::weapon_others);

    inline constexpr auto slots = std::to_array<Slot>({
        {
            .list = &game::WeaponCompleteDef::scopes,
            .count = 6uz,
            .bits = bit_field(^^game::WeaponFields::weapon_scopes),
            .title = "Sight",
        },
        {
            .list = &game::WeaponCompleteDef::under_barrels,
            .count = 3uz,
            .bits = bit_field(^^game::WeaponFields::weapon_under_barrels),
            .title = "Under Barrel",
        },
        {
            .list = &game::WeaponCompleteDef::others,
            .count = other_bits.width,
            .bits = other_bits,
        },
    });

    [[nodiscard]] inline const game::WeaponCompleteDef& definition(const game::Weapon weapon) {
        return *game::bg_weapon_complete_defs.get()[weapon.fields.weapon_idx];
    }

    [[nodiscard]] inline std::string_view name_into(const game::Weapon weapon, const std::span<char> buffer) {
        return game::bg_get_weapon_name_complete(weapon, false, buffer.data(), buffer.size());
    }

    [[nodiscard]] inline std::string name(const game::Weapon weapon) {
        std::array<char, 1024uz> buffer{};

        return std::string{name_into(weapon, buffer)};
    }

    [[nodiscard]] inline std::string_view variant_into(game::Weapon weapon, const std::span<char> buffer) {
        weapon.fields.weapon_variation = 0u;
        weapon.fields.scope_variation = 0u;

        return name_into(weapon, buffer);
    }

    [[nodiscard]] inline std::string variant(const game::Weapon weapon) {
        std::array<char, 1024uz> buffer{};

        return std::string{variant_into(weapon, buffer)};
    }

    [[nodiscard]] inline std::string caption(const game::Weapon weapon) {
        return localize::label(definition(weapon).sz_display_name);
    }

    [[nodiscard]] inline std::span<game::WeaponCompleteDef* const> definitions() {
        return {game::bg_weapon_complete_defs.get() + 1, *game::bg_last_parsed_weapon_index.get()};
    }

    [[nodiscard]] inline Attachments listed(const game::WeaponCompleteDef& weapon, const Slot& slot) {
        return {weapon.*slot.list, weapon.*slot.list != nullptr ? slot.count : 0uz};
    }

    [[nodiscard]] inline std::ranges::view auto attachments_of(const game::WeaponCompleteDef& weapon) {
        return slots
            | std::views::transform([&weapon](const Slot& slot) {
                return listed(weapon, slot);
            })
            | std::views::join
            | non_null;
    }

    [[nodiscard]] inline std::ranges::view auto fitted(
        const game::WeaponCompleteDef& definition,
        const std::uint32_t code
    ) {
        const auto word = code << slots.front().bits.shift;

        return slots
            | std::views::transform([&definition, word](const Slot& slot) {
                const auto list = listed(definition, slot);
                const auto value = bits_at(word, slot.bits);
                const auto picked = slot.title ? (1u << value) >> 1u : value;

                return std::views::zip(std::views::iota(0uz), list)
                    | std::views::filter([picked](const auto& entry) {
                        return has_bit(picked, std::get<0>(entry));
                    })
                    | std::views::values;
            })
            | std::views::join;
    }

    [[nodiscard]] inline bool accepts_camo(const game::WeaponDef& weapon, const std::uint32_t camo) {
        const auto* const targets = weapon.camo_material_target;

        return camo == 0u
            or weapon.gun_x_model[camo] != nullptr
            or (targets != nullptr and targets[camo - 1u] != nullptr);
    }

    [[nodiscard]] inline std::optional<game::Weapon> armed(const game::Weapon weapon) {
        return weapon.fields.weapon_idx != 0u ? std::optional{weapon} : std::nullopt;
    }

    [[nodiscard]] inline std::optional<game::Weapon> registered(const std::string& name) {
        return armed(game::bg_find_weapon_for_name(name.c_str()));
    }

    [[nodiscard]] inline std::optional<game::Weapon> parsed(const std::string& name) {
        return armed(game::g_get_weapon_for_name(name.c_str()));
    }

    [[nodiscard]] inline std::optional<game::Weapon> from_reference(const std::string_view reference) {
        return registered(formatted("{}_mp", reference));
    }

    [[nodiscard]] inline std::optional<Category> category_of(const std::string_view reference) {
        const std::string_view kind{string_table::value(stats_table, reference, class_column).value_or("")};

        return categories | find(kind, &Category::kind);
    }

    [[nodiscard]] inline std::vector<Listing> listings(const Category& category) {
        const auto& table = string_table::find(stats_table.table);

        return string_table::rows(table)
            | std::views::filter([&table, &category](const std::int32_t row) {
                return string_table::cell(table, row, class_column) == category.kind
                    and not std::string_view{string_table::cell(table, row, stats_table.key)}.empty();
            })
            | std::views::transform([&table](const std::int32_t row) {
                return Listing{
                    .reference = string_table::cell(table, row, stats_table.key),
                    .name = string_table::cell(table, row, display_name_column),
                };
            })
            | std::ranges::to<std::vector>();
    }

    [[nodiscard]] inline std::optional<std::uint32_t> camo_number(const std::string_view reference) {
        return string_table::value(camo_table, reference, camo_number_column).and_then(from_decimal<std::uint32_t>);
    }

    [[nodiscard]] inline bool supports_camo(const std::string_view reference, const std::uint32_t camo) {
        if (const auto loaded = from_reference(reference)) {
            return accepts_camo(*definition(*loaded).weap_def, camo);
        }

        return camo == 0u or category_of(reference).value_or(Category{}).camos;
    }

    // CG_UpdateWeaponViewmodels builds the view model DObj and its anim tree again, from the asset's models, when the
    // held weapon differs from these two.
    inline void rebuild_view_model() {
        auto& cg = *game::cg.get();
        cg.player_weapon_info.weapon = {};
        cg.prev_viewmodel_weapon = {};
    }

    [[nodiscard]] inline std::optional<game::Weapon> held() {
        const auto client = player::local();

        return player::connected(client) ? armed(player::entity(client).client->ps.weap_common.weapon) : std::nullopt;
    }

    [[nodiscard]] auto& active(auto& state, const game::PlayerHandIndex hand) {
        return state.weap_state[std::to_underlying(hand)];
    }

    // Lets a hand fire at once, whatever it was doing.
    inline void make_ready(game::PlayerActiveWeaponState& hand) {
        hand.weapon_state = game::WeaponState::ready;
        hand.weapon_time = 0;
        hand.weapon_delay = 0;
    }

    inline void pm_start_weapon_anim(
        game::PlayerState& state,
        const game::WeaponAnimNumber animation,
        const game::PlayerHandIndex hand
    ) {
        auto& started = active(state, hand);

        if (state.pm_type < game::PmType::dead) {
            started.weap_anim = (~started.weap_anim & game::weap_anim_toggle) | std::to_underlying(animation);
        }
    }

    [[nodiscard]] inline const game::XAnimParts* anim_parts(const game::WeapAnimFiles animation) {
        return game::cg.get()->weap_anim_arrays.normal_anim_array[std::to_underlying(animation)];
    }

    [[nodiscard]] inline int frame_count(const game::WeapAnimFiles animation) {
        return std::max(int{anim_parts(animation)->numframes}, 1);
    }

    [[nodiscard]] inline game::XAnimTree* view_model_tree(const game::PlayerHandIndex hand) {
        return game::cg_view_model_hand.get()[std::to_underlying(hand)].tree;
    }
}
