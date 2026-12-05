#pragma once

#include "game/gsc.hpp"
#include "game/keys.hpp"
#include "game/player.hpp"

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
        return {store, group, {}};
    }

    [[nodiscard]] inline std::optional<Path> squad(const Store& store, const game::StatsGroup group) {
        using enum game::StatsGroup;
        const auto members = group == ranked ? "squadMembers" : "privateMatchSquadMembers";

        return one_of(group, ranked, private_) ? std::optional{store / group / members} : std::nullopt;
    }

    [[nodiscard]] inline std::optional<game::StructuredDataBuffer> client_buffer(const Store& store) {
        const auto exists = game::db_x_asset_exists(game::XAssetType::structured_data_def, store.def);
        auto* const data = exists ? store.client(keys::local_client) : nullptr;

        return data != nullptr ? std::optional{game::StructuredDataBuffer{data, store.size}} : std::nullopt;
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

    [[nodiscard]] inline std::set<std::string_view> enum_values(const Path& path) {
        const auto found = lookup(path);
        const auto& enumeration = found.def->enums[found.type->u.enum_index];

        return std::span{enumeration.entries, static_cast<std::size_t>(enumeration.entry_count)}
            | std::views::transform([](const game::StructuredDataEnumEntry& entry) {
                return std::string_view{game::sl_convert_to_string(entry.string)};
            })
            | std::ranges::to<std::set>();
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

        tasks::main.once([path, text] {
            if (const auto buffer = client_buffer(path.store)) {
                write_to(*buffer, path, text);
                game::live_storage_stats_write_needed(keys::local_client);
            }
        });

        if (const auto local = player::local(); player::connected(local)) {
            player::order(local, [path = std::move(path), text = std::move(text)](game::Gentity& self) {
                const auto client = static_cast<std::int32_t>(player::number(self));

                write_to({path.store.server(client), path.store.size}, path, text);
            });
        }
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
            const auto root = squad(store, group).value() / member / "loadouts";

            return std::views::iota(0uz, store.loadouts)
                | std::views::transform([first, root](const std::size_t index) {
                    return Loadout{first + index, root / index};
                });
        };

        const auto in_use = [](const Loadout& loadout) {
            return read<bool>(loadout.path / "inUse");
        };

        return std::views::concat(held(standard, 0uz), held(extended, standard.loadouts) | std::views::filter(in_use))
            | std::ranges::to<std::vector>();
    }
}
