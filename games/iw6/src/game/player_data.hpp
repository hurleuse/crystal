#pragma once

#include <algorithm>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <ranges>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

#include "core/ranges.hpp"
#include "core/text.hpp"
#include "game/game.hpp"
#include "game/gsc.hpp"
#include "game/keys.hpp"
#include "game/player.hpp"
#include "game/string_table.hpp"
#include "game/structs/assets.hpp"
#include "game/structs/server.hpp"
#include "memory/address.hpp"
#include "tasks.hpp"

namespace crystal::player_data {
    using AnyValue = std::variant<std::string, std::int32_t, bool>;

    template<typename T>
    concept Value = std::constructible_from<AnyValue, std::in_place_type_t<T>>;

    struct Store {
        const char* def;
        std::uint32_t size;
        std::size_t loadouts;
        memory::Symbol<std::uint8_t*(std::int32_t)> client;
        memory::Symbol<std::uint8_t*(std::int32_t)> server;
    };

    inline constexpr Store standard{
        .def = "mp/playerdata.def",
        .size = 0x93FCu,
        .loadouts = 6uz,
        .client = game::live_storage_get_persistent_data_buffer,
        .server = game::sv_get_client_persistent_data_buffer,
    };

    inline constexpr Store extended{
        .def = "mp/playerdata_ex.def",
        .size = 0x2414u,
        .loadouts = 4uz,
        .client = game::live_storage_get_persistent_loadout_data_buffer,
        .server = game::sv_get_client_loadout_data_buffer,
    };

    struct Path {
        Store store;
        game::StatsGroup group;
        std::vector<std::string> keys;

        [[nodiscard]] Path operator/(const std::string_view key) const {
            auto deeper = *this;
            deeper.keys.emplace_back(key);

            return deeper;
        }

        [[nodiscard]] Path operator/(const std::integral auto index) const {
            return *this / decimal(index);
        }
    };

    struct Loadout {
        std::size_t number;
        Path path;
    };

    [[nodiscard]] inline Path operator/(const Store& store, const game::StatsGroup group) {
        return {
            .store = store,
            .group = group,
            .keys = {},
        };
    }

    [[nodiscard]] inline std::optional<Path> squad(const Store& store, const game::StatsGroup group) {
        using enum game::StatsGroup;
        const auto members = group == ranked ? "squadMembers" : "privateMatchSquadMembers";

        return one_of(group, ranked, private_) ? std::optional{store / group / members} : std::nullopt;
    }

    [[nodiscard]] inline std::optional<game::StructuredDataBuffer> client_buffer(const Store& store) {
        const auto exists = game::db_x_asset_exists(game::XAssetType::structured_data_def, store.def);
        auto* const data = exists ? store.client(keys::local_client) : nullptr;

        return data != nullptr
            ? std::optional{game::StructuredDataBuffer{
                .data = data,
                .size = store.size,
            }}
            : std::nullopt;
    }

    [[nodiscard]] inline game::StructuredDataLookup lookup(const Path& path) {
        auto* const def = game::structured_data_def_get_asset(path.store.def, path.store.size);
        game::StructuredDataLookup result{};
        game::live_storage_initialize_structured_data_lookup_for_stats_group(def, &result, path.group);

        gsc::with_strings(path.keys, [&result](const game::ScrString* const names, const std::int32_t count) {
            std::int32_t reached{};
            game::structured_data_navigate_by_strings(&result, names, count, &reached);
        });

        return result;
    }

    [[nodiscard]] inline std::vector<std::string_view> enum_values(const Path& path) {
        const auto found = lookup(path);
        const auto& enumeration = found.def->enums[found.type->u.enum_index];

        auto values = std::span{enumeration.entries, static_cast<std::size_t>(enumeration.entry_count)}
            | std::views::transform([](const game::StructuredDataEnumEntry& entry) {
                return std::string_view{game::sl_convert_to_string(entry.string)};
            })
            | std::ranges::to<std::vector>();

        std::ranges::sort(values);
        const auto extra = std::ranges::unique(values);
        values.erase(extra.begin(), extra.end());

        return values;
    }

    [[nodiscard]] inline std::size_t string_limit(const Path& path) {
        return static_cast<std::size_t>(lookup(path).type->u.string_data_length) - 1uz;
    }

    template<Value T>
    [[nodiscard]] T read(const Path& path) {
        auto buffer = client_buffer(path.store);

        if (not buffer) {
            return T{};
        }

        return gsc::with_strings(path.keys, [&](const game::ScrString* const names, const std::int32_t count) -> T {
            const auto fetch = [&](const auto getter) {
                return getter(names, count, &*buffer, path.group, path.store.def, path.store.size);
            };

            if constexpr (std::same_as<T, std::string>) {
                return fetch(game::live_storage_data_get_internal_string_internal);
            } else {
                return static_cast<T>(fetch(game::live_storage_data_get_internal_int_internal));
            }
        });
    }

    inline void write_to(game::StructuredDataBuffer buffer, const Path& path, const std::string& text) {
        gsc::with_strings(path.keys, [&](const game::ScrString* const names, const std::int32_t count) {
            game::live_storage_data_set_internal_string_for_def(
                names,
                count,
                text.c_str(),
                &buffer,
                nullptr,
                path.group,
                path.store.def,
                path.store.size
            );
        });
    }

    template<Value T>
    void write(Path path, const T& value) {
        auto text = formatted(std::same_as<T, std::string> ? "{}" : "{:d}", value);

        if (const auto local = player::local(); player::connected(local)) {
            player::order(local, [path, text](game::Gentity& self) {
                const auto client = static_cast<std::int32_t>(player::number(self));
                const game::StructuredDataBuffer server{
                    .data = path.store.server(client),
                    .size = path.store.size,
                };

                write_to(server, path, text);
            });
        }

        tasks::main.once([path = std::move(path), text = std::move(text)] {
            if (const auto buffer = client_buffer(path.store)) {
                write_to(*buffer, path, text);
                game::live_storage_stats_write_needed(keys::local_client);
            }
        });
    }

    inline void write_reserved(const game::StatsGroup group, std::string name, const std::int32_t value) {
        if (const auto local = player::local(); player::connected(local)) {
            player::order(local, [group, name, value](game::Gentity& self) {
                const auto client = static_cast<std::int32_t>(player::number(self));

                game::live_storage_player_data_set_reserved_int(
                    standard.server(client),
                    name.c_str(),
                    value,
                    nullptr,
                    group
                );
            });
        }

        tasks::main.once([group, name = std::move(name), value] {
            if (const auto buffer = client_buffer(standard)) {
                game::live_storage_player_data_set_reserved_int(buffer->data, name.c_str(), value, nullptr, group);
                game::live_storage_stats_write_needed(keys::local_client);
            }
        });
    }

    inline constexpr auto ranked_squad_members = 10;
    inline constexpr auto private_squad_members = 6;

    [[nodiscard]] inline std::int32_t rank_xp(const std::int32_t rank) {
        constexpr string_table::Keyed table{
            .table = "mp/rankTable.csv",
            .key = 0,
        };
        const auto max_rank = from_decimal<std::int32_t>(string_table::value(table, "maxrank", 1).value()).value();
        const auto clamped = std::clamp(rank, 0, max_rank);
        const auto column = clamped == max_rank ? 7 : 2;

        return from_decimal<std::int32_t>(string_table::value(table, decimal(clamped), column).value()).value();
    }

    inline void sync_rank_in(game::StructuredDataBuffer buffer, const std::string& xp) {
        using enum game::StatsGroup;

        write_to(buffer, standard / ranked / "experience", xp);

        const auto ranked_squad = squad(standard, ranked).value();

        for (const auto index : std::views::iota(0, ranked_squad_members)) {
            write_to(buffer, ranked_squad / index / "squadMemXP", xp);
        }

        const auto private_squad = squad(standard, private_).value();

        for (const auto index : std::views::iota(0, private_squad_members)) {
            write_to(buffer, private_squad / index / "squadMemXP", xp);
        }
    }

    inline void sync_rank(const std::int32_t rank) {
        tasks::main.once([rank] {
            if (const auto buffer = client_buffer(standard)) {
                sync_rank_in(*buffer, decimal(rank_xp(rank)));
                game::live_storage_stats_write_needed(keys::local_client);
            }
        });

        if (const auto local = player::local(); player::connected(local)) {
            player::order(local, [rank](game::Gentity& self) {
                const auto client = static_cast<std::int32_t>(player::number(self));
                const game::StructuredDataBuffer server{
                    .data = standard.server(client),
                    .size = standard.size,
                };

                sync_rank_in(server, decimal(rank_xp(rank)));
            });
        }
    }

    inline void sync_prestige(const std::int32_t prestige) {
        using enum game::StatsGroup;

        write_reserved(ranked, "prestigeLevel", prestige);
        write(standard / ranked / "prestige", prestige);
    }

    inline void assign(const Path& path, const std::int32_t value) {
        gsc::with_strings(path.keys, [&](const game::ScrString* const names, const std::int32_t count) {
            game::live_storage_player_data_set_int_by_name_array(keys::local_client, names, count, value, path.group);
        });
    }

    [[nodiscard]] inline bool has_loadouts() {
        return squad(standard, game::live_storage_get_stats_group_for_game_mode()) and client_buffer(standard);
    }

    [[nodiscard]] inline std::vector<Loadout> loadouts() {
        const auto group = game::live_storage_get_stats_group_for_game_mode();
        auto buffer = client_buffer(standard).value();
        const auto member = game::live_storage_get_squad_member_index(group, &buffer);

        const auto held = [group, member](const Store& store, const std::size_t first) {
            return std::views::iota(0uz, store.loadouts)
                | std::views::transform([first, root = squad(store, group).value() / member / "loadouts"](const std::size_t index) {
                    return Loadout{
                        .number = first + index,
                        .path = root / index,
                    };
                });
        };

        const auto in_use = [](const Loadout& loadout) {
            return read<bool>(loadout.path / "inUse");
        };

        return std::views::concat(held(standard, 0uz), held(extended, standard.loadouts) | std::views::filter(in_use))
            | std::ranges::to<std::vector>();
    }
}
