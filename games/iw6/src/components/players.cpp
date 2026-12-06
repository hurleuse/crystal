#include "components/menu.hpp"
#include "game/level.hpp"
#include "game/player.hpp"
#include "settings.hpp"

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

        constexpr auto reach = 65536.0f;
        constexpr auto clearance = 16.0f;
        constexpr auto scenery_mask = 0x80A831;
        constexpr auto name_limit = sizeof(game::ClientState::name) - 1uz;
        constexpr gui::menu::Range ranks{0.0f, 59.0f, 1.0f};
        constexpr gui::menu::Range prestiges{0.0f, 10.0f, 1.0f};

        [[nodiscard]] std::optional<Settings::Player> saved(const std::size_t client) {
            return saved_on_map([client](const Settings::Map& map) {
                return map.players[client];
            });
        }

        [[nodiscard]] Settings::Player recorded(const game::Gclient& client) {
            const auto& state = client.sess.cs;

            return {
                .name = state.name,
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
            state.rank = player.rank;
            state.prestige = player.prestige;
        }

        void reload(const std::size_t client) {
            if (const auto record = saved(client)) {
                restore(player::entity(client).client->sess.cs, *record);
            }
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
            const auto record = recorded(*player.client);

            save_on_map([&](Settings::Map& map) {
                map.players[player::number(player)] = record;
            });

            menu::toast(formatted("Saved {}", record.name));
        }

        auto aims = std::to_array<Aim>({
            {"Teleport To", teleport, feet, Target::crosshair},
            {"Look At", face, eyes, Target::crosshair},
        });

        template<typename Shown, typename T>
        [[nodiscard]] gui::menu::Bound<Shown> edited(
            const std::size_t client,
            const std::shared_ptr<Settings::Player>& shown,
            T Settings::Player::* const field
        ) {
            return {
                .get = [shown, field] {
                    return (*shown).*field;
                },
                .set = [client, shown, field](const T& value) {
                    (*shown).*field = value;
                    player::order(client, [record = *shown](game::Gentity& player) {
                        restore(player.client->sess.cs, record);
                    });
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

            rows.append_range(std::to_array<gui::menu::Row>({
                {"Kill", gui::menu::Action{player::ordered(client, [](game::Gentity& player) {
                    game::player_cmd_suicide(game::ScrEntref{static_cast<std::uint16_t>(player.s.number), 0});
                })}},
                {"Kick", gui::menu::Action{player::ordered(client, [](game::Gentity& player) {
                    game::sv_kick_client_num(player.s.number, "EXE_PLAYERKICKED");
                })}},
                {"Rename", gui::menu::Text{edited<std::string>(client, shown, &Settings::Player::name), name_limit}},
                {"Rank", gui::menu::Slider{edited<float>(client, shown, &Settings::Player::rank), ranks}},
                {"Prestige", gui::menu::Slider{edited<float>(client, shown, &Settings::Player::prestige), prestiges}},
            }));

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
                static void client_spawn(const auto next, game::Gentity* const player, auto...) {
                    const auto record = saved(player::number(*player));

                    if (not record or player->client->sess.session_state != game::SessionState::playing) {
                        return next();
                    }

                    const auto& [origin, angles] = record->location;

                    next(player, origin.data(), angles.data());
                }

                static void player_cmd_set_rank(const auto next, const game::ScrEntref reference) {
                    next();
                    reload(reference.number);
                }

                static void client_userinfo_changed(const auto next, const std::int32_t client) {
                    next();
                    reload(static_cast<std::size_t>(client));
                }
            };

            struct Builtins {
                static std::optional<Settings::Team> saved_team(const game::Gentity& self) {
                    return saved(player::number(self)).and_then(&Settings::Player::team);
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
