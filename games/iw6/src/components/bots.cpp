#include <algorithm>
#include <string_view>
#include <vector>

#include "components/menu.hpp"
#include "game/game.hpp"
#include "game/gsc.hpp"
#include "game/structs/server.hpp"
#include "game/structs/shared.hpp"
#include "plan.hpp"
#include "settings.hpp"

namespace crystal {
    namespace {
        enum class Side {
            enemy,
            friendly,
        };

        Side side{};

        void spawn() {
            if (game::sv_loaded()) {
                gsc::post([chosen = side] {
                    gsc::call(gsc::level, "bots::spawn_bot", chosen);
                });
            }
        }

        struct Bots : Component<Bots> {
            struct Hooks {
                static void sv_kick_client_num(const auto next, auto, const char* const reason) {
                    if (reason != std::string_view{"EXE_PLAYERKICKED_BOT_BALANCE"}) {
                        next();
                    }
                }

                static void sv_bot_think(const auto next, game::Client* const client, game::Usercmd* const command) {
                    next();

                    if (settings<Settings::Bots>()->frozen) {
                        const auto time = command->server_time;
                        *command = client->gentity->client->sess.cmd;
                        command->server_time = time;
                        command->buttons = 0u;
                        command->forwardmove = 0;
                        command->rightmove = 0;
                        std::ranges::fill(command->remote_control_move, char{});
                    }
                }
            };

            struct Menu {
                static std::vector<gui::menu::Row> bots() {
                    std::vector<gui::menu::Row> rows{};
                    rows.reserve(2uz);
                    rows.emplace_back(
                        "Spawn Bot",
                        gui::menu::choice(gui::menu::bound(side), gui::menu::Action{.run = spawn})
                    );
                    rows.push_back(setting_row<^^Settings::Bots::frozen>());

                    return rows;
                }
            };
        };
    }
}
