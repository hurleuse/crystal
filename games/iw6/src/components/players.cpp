#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <ranges>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "components/menu.hpp"
#include "core/error.hpp"
#include "core/ranges.hpp"
#include "core/reflect.hpp"
#include "core/text.hpp"
#include "core/vector.hpp"
#include "game/game.hpp"
#include "game/keys.hpp"
#include "game/level.hpp"
#include "game/player.hpp"
#include "game/player_data.hpp"
#include "game/structs/assets.hpp"
#include "game/structs/server.hpp"
#include "game/structs/shared.hpp"
#include "plan.hpp"
#include "settings.hpp"
#include "tasks.hpp"

namespace crystal {
    namespace {
        enum class Target {
            crosshair,
            self,
        };

        struct Aim {
            const char* label;
            void (*effect)(game::Gentity&, const Vector&);
            Vector (*self)(const game::Gentity&);
            Target target;
        };

        struct BotSlot {
            Settings::Team team;
            std::size_t index;
        };

        std::array<std::optional<BotSlot>, game::max_clients> bot_slots{};

        constexpr auto reach = 65536.0f;
        constexpr auto clearance = 16.0f;
        constexpr auto scenery_mask = 0x80A831;
        constexpr auto name_limit = sizeof(game::ClientState::name) - 1uz;
        constexpr auto clan_tag_limit = sizeof(game::ClientInfo::elite_clan_tag_text) - 1uz;
        constexpr gui::menu::Range ranks{
            .min = 0.0f,
            .max = 59.0f,
            .step = 1.0f,
        };
        constexpr gui::menu::Range prestiges{
            .min = 0.0f,
            .max = 10.0f,
            .step = 1.0f,
        };

        [[nodiscard]] bool is_local_human(const std::size_t client) {
            if (client >= game::max_clients) {
                return false;
            }

            const auto& entry = game::svs.get()->clients[client];

            return entry.header.netchan.remote_address.type == game::Netadrtype::loopback
                and entry.test_client == game::TestClientType::none;
        }

        [[nodiscard]] bool is_mp() {
            return game::live_storage_get_stats_group_for_game_mode() != game::StatsGroup::coop;
        }

        void apply_clan_tag(game::ClientState& state, const std::string_view tag) {
            if (tag.empty()) {
                state.elite_clan_tag_text[0] = '\0';
                state.use_elite_clan_tag = std::to_underlying(game::ClanTagStyle::none);

                return;
            }

            const auto unchanged = state.elite_clan_tag_text == tag
                and state.use_elite_clan_tag != std::to_underlying(game::ClanTagStyle::none);

            copy_terminated(state.elite_clan_tag_text, tag);

            if (not unchanged) {
                state.use_elite_clan_tag = std::to_underlying(game::ClanTagStyle::plain);
            }
        }

        void sync_clan_tag(const std::size_t client, std::string tag) {
            tasks::main.once([client, tag = std::move(tag)] {
                game::gamer_profile_set_using_elite_clan_tag(keys::local_client, false);
                game::gamer_profile_set_clan_name(keys::local_client, tag.c_str());
                game::gamer_profile_update_profile_and_save_if_needed(keys::local_client);

                if (std::string stored = game::gamer_profile_get_clan_name(keys::local_client); stored != tag) {
                    player::order(client, [stored = std::move(stored)](game::Gentity& player) {
                        apply_clan_tag(player.client->sess.cs, stored);
                    });
                }
            });
        }

        [[nodiscard]] std::optional<const Settings::Player&> saved(
            const Settings::Maps& maps,
            const std::size_t client
        ) {
            const auto map = lookup(maps, level::map_name());
            if (not map) {
                return std::nullopt;
            }

            if (const auto& slot = bot_slots[client]) {
                return map->bot_profiles.for_team(slot->team)[slot->index];
            }

            return map->players[client];
        }

        [[nodiscard]] Settings::Player recorded(const game::Gclient& client) {
            const auto& state = client.sess.cs;
            const auto tagged = state.use_elite_clan_tag != std::to_underlying(game::ClanTagStyle::none);

            return {
                .name = state.name,
                .clan_tag = tagged ? std::string{state.elite_clan_tag_text} : std::string{},
                .rank = state.rank,
                .prestige = state.prestige,
                .team = reflect::enum_value<Settings::Team>(reflect::enum_name(state.team).value()),
                .location = {
                    .origin = std::to_array(client.ps.origin),
                    .angles = std::to_array(client.ps.viewangles),
                },
            };
        }

        void restore(game::ClientState& state, const Settings::Player& player) {
            copy_terminated(state.name, player.name);
            apply_clan_tag(state, player.clan_tag);
            state.rank = player.rank;
            state.prestige = player.prestige;
        }

        [[nodiscard]] Vector feet(const game::Gentity& player) {
            return std::to_array(player.client->ps.origin);
        }

        [[nodiscard]] Vector eyes(const game::Gentity& player) {
            Vector eye{};
            game::g_get_player_view_origin(&player.client->ps, eye.data());

            return eye;
        }

        [[nodiscard]] Vector crosshair(const game::Gentity& player) {
            const auto start = eyes(player);
            Vector forward{};
            game::Trace trace{};

            game::angle_vectors(player.client->ps.viewangles, forward.data(), nullptr, nullptr);

            game::g_locational_trace(
                &trace,
                start.data(),
                (start + forward * reach).data(),
                player.s.number,
                scenery_mask,
                nullptr
            );

            return start + forward * (reach * trace.fraction) + vector_at(trace.normal) * clearance;
        }

        void teleport(game::Gentity& player, const Vector& origin) {
            game::teleport_player(&player, origin.data(), player.client->ps.viewangles);
        }

        void face(game::Gentity& player, const Vector& point) {
            Vector angles{};

            game::vectoangles((point - eyes(player)).data(), angles.data());
            game::set_client_view_angle(&player, angles.data());
        }

        void save(game::Gentity& player) {
            auto record = recorded(*player.client);
            auto message = formatted("Saved {}", record.name);

            save_on_map([&](Settings::Map& map) {
                const auto client = player::number(player);
                if (const auto& slot = bot_slots[client]) {
                    record.team = slot->team;
                    map.bot_profiles.for_team(slot->team)[slot->index] = std::move(record);
                } else {
                    map.players[client] = std::move(record);
                }
            });

            menu::toast(std::move(message));
        }

        auto aims = std::to_array<Aim>({
            {
                .label = "Teleport To",
                .effect = teleport,
                .self = feet,
                .target = Target::crosshair,
            },
            {
                .label = "Look At",
                .effect = face,
                .self = eyes,
                .target = Target::crosshair,
            },
        });

        template<typename Shown, typename T, typename Sync = void (*)(const T&)>
        [[nodiscard]] gui::menu::Bound<Shown> edited(
            const std::size_t client,
            const std::shared_ptr<Settings::Player>& shown,
            T Settings::Player::* const field,
            Sync sync = nullptr
        ) {
            return {
                .get = [shown, field] {
                    return (*shown).*field;
                },
                .set = [client, shown, field, sync](const T& value) {
                    (*shown).*field = value;
                    player::order(client, [record = *shown](game::Gentity& player) {
                        restore(player.client->sess.cs, record);
                    });

                    if (sync != nullptr and is_local_human(client) and is_mp()) {
                        sync(value);
                    }
                },
            };
        }

        [[nodiscard]] gui::menu::Bound<std::string> edited_clan_tag(
            const std::size_t client,
            const std::shared_ptr<Settings::Player>& shown
        ) {
            return {
                .get = [shown] {
                    return shown->clan_tag;
                },
                .set = [client, shown](const std::string& value) {
                    if (shown->clan_tag == value) {
                        return;
                    }

                    shown->clan_tag = value;
                    player::order(client, [tag = value](game::Gentity& player) {
                        apply_clan_tag(player.client->sess.cs, tag);
                    });

                    if (is_local_human(client)) {
                        sync_clan_tag(client, value);
                    }
                },
            };
        }

        [[nodiscard]] gui::menu::Page player_page(const std::size_t client) {
            const auto shown = std::make_shared<Settings::Player>(recorded(*player::entity(client).client));
            std::vector<gui::menu::Row> rows{};

            for (auto& aim : aims) {
                rows.emplace_back(
                    aim.label,
                    gui::menu::choice(
                        gui::menu::bound(aim.target),
                        gui::menu::Action{[client, &aim] {
                            const auto locate = aim.target == Target::crosshair ? crosshair : aim.self;

                            player::order(client, [effect = aim.effect, locate](game::Gentity& player) {
                                effect(player, locate(player::entity(player::local())));
                            });
                        }}
                    )
                );
            }

            rows.emplace_back(
                "Kill",
                gui::menu::Action{.run = player::ordered(client, [](game::Gentity& player) {
                    game::player_cmd_suicide(game::ScrEntref{
                        .number = static_cast<std::uint16_t>(player.s.number),
                        .class_number = 0,
                    });
                })}
            );
            rows.emplace_back(
                "Kick",
                gui::menu::Action{.run = player::ordered(client, [](game::Gentity& player) {
                    game::sv_kick_client_num(player.s.number, "EXE_PLAYERKICKED");
                })}
            );
            rows.emplace_back(
                "Rename",
                gui::menu::Text{
                    .value = edited<std::string>(client, shown, &Settings::Player::name),
                    .limit = name_limit,
                }
            );
            rows.emplace_back(
                "Clan Tag",
                gui::menu::Text{
                    .value = edited_clan_tag(client, shown),
                    .limit = clan_tag_limit,
                }
            );
            rows.emplace_back(
                "Rank",
                gui::menu::Slider{
                    .value = edited<float>(client, shown, &Settings::Player::rank, player_data::sync_rank),
                    .range = ranks,
                }
            );
            rows.emplace_back(
                "Prestige",
                gui::menu::Slider{
                    .value = edited<float>(client, shown, &Settings::Player::prestige, player_data::sync_prestige),
                    .range = prestiges,
                }
            );

            if (shown->team) {
                rows.emplace_back("Team", gui::menu::choice<Settings::Team>({
                    .get = [shown] {
                        return *shown->team;
                    },
                    .set = [client, shown](const Settings::Team team) {
                        shown->team = team;
                        player::call(client, "players::change_team", team);
                    },
                }));
            }

            rows.emplace_back("Save", gui::menu::Action{player::ordered(client, save)});

            // Editing these controls queues a player order. Keep the edited values until the page is reopened.
            return {
                .title = shown->name,
                .rows = std::move(rows),
                .edits_change_rows = false,
            };
        }

        struct Players : Component<Players> {
            struct Hooks {
                static const char* client_connect(const auto next, const std::int32_t client, auto) {
                    bot_slots[static_cast<std::size_t>(client)].reset();

                    return next();
                }

                static void client_spawn(const auto next, game::Gentity* const player, auto...) {
                    if (player->client->sess.session_state != game::SessionState::playing) {
                        return next();
                    }

                    const auto& [maps] = settings<Settings::Maps>();
                    const auto record = saved(maps, player::number(*player));
                    if (not record) {
                        return next();
                    }

                    const auto& [origin, angles] = record->location;

                    next(player, origin.data(), angles.data());
                }

                static void player_cmd_set_rank(const auto next, const game::ScrEntref reference) {
                    next();

                    const auto client = static_cast<std::size_t>(reference.number);
                    const auto& [maps] = settings<Settings::Maps>();

                    if (const auto record = saved(maps, client)) {
                        restore(player::entity(client).client->sess.cs, *record);
                    } else if (is_local_human(client) and is_mp()) {
                        auto& state = player::entity(client).client->sess.cs;
                        state.rank = game::live_get_rank_mp(keys::local_client);
                        state.prestige = game::live_get_prestige_mp(keys::local_client);
                    }
                }

                static void client_userinfo_changed(const auto next, const std::int32_t client_num) {
                    next();

                    const auto client = static_cast<std::size_t>(client_num);
                    auto& session = player::entity(client).client->sess;
                    if (session.connected == game::ClientConnected::connecting
                        and game::svs.get()->clients[client].header.netchan.remote_address.type == game::Netadrtype::bot) {
                        return;
                    }

                    const auto& [maps] = settings<Settings::Maps>();
                    const auto record = saved(maps, client);

                    if (record) {
                        restore(session.cs, *record);
                    } else if (is_local_human(client)) {
                        auto& state = session.cs;
                        const auto style = game::gamer_profile_get_using_elite_clan_tag(keys::local_client);

                        state.use_elite_clan_tag = std::to_underlying(style);
                        copy_terminated(
                            state.elite_clan_tag_text,
                            style == game::ClanTagStyle::none
                                ? ""
                                : game::gamer_profile_get_elite_clan_tag_text(keys::local_client)
                        );
                    }
                }
            };

            struct Builtins {
                static void assign_bot_profile(game::Gentity& self, const Settings::Team team) {
                    const auto client = player::number(self);
                    if (client >= game::max_clients or not player::connected(client)
                        or game::svs.get()->clients[client].test_client != game::TestClientType::bot) {
                        gsc::error("assign_bot_profile requires a connected bot");
                    }

                    auto& assignment = bot_slots[client];
                    if (assignment) {
                        if (assignment->team != team) {
                            gsc::error("assign_bot_profile cannot change a bot's profile team");
                        }

                        return;
                    }

                    std::array<bool, game::max_clients> occupied{};

                    for (const auto& [index, slot] : bot_slots | std::views::enumerate) {
                        if (slot and slot->team == team and player::connected(static_cast<std::size_t>(index))) {
                            occupied[slot->index] = true;
                        }
                    }

                    assignment = BotSlot{
                        .team = team,
                        .index = checked(occupied | index_of(false)),
                    };

                    const auto& [maps] = settings<Settings::Maps>();
                    if (const auto record = saved(maps, client)) {
                        restore(self.client->sess.cs, *record);
                    }
                }

                static std::optional<Settings::Team> restore_connected_profile(game::Gentity& self) {
                    const auto client = player::number(self);
                    if (client >= game::max_clients or self.client == nullptr) {
                        gsc::error("restore_connected_profile requires a client");
                    }

                    if (bot_slots[client]) {
                        return std::nullopt;
                    }

                    const auto& [maps] = settings<Settings::Maps>();
                    if (const auto record = saved(maps, client)) {
                        if (game::svs.get()->clients[client].test_client != game::TestClientType::none) {
                            restore(self.client->sess.cs, *record);
                        }

                        return record->team;
                    }

                    return std::nullopt;
                }
            };

            struct Menu {
                static std::vector<gui::menu::Row> players() {
                    return std::views::iota(0uz, game::max_clients)
                        | std::views::filter(player::connected)
                        | std::views::transform([](const std::size_t client) {
                            return gui::menu::Row{
                                player::entity(client).client->sess.cs.name,
                                gui::menu::Submenu{gui::menu::available(
                                    std::bind_front(player::connected, client),
                                    menu::disconnected,
                                    std::bind_front(player_page, client)
                                )},
                            };
                        })
                        | std::ranges::to<std::vector>();
                }
            };
        };
    }
}
