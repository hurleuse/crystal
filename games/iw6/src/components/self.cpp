#include <algorithm>
#include <array>
#include <cstddef>
#include <ranges>
#include <string>
#include <utility>
#include <vector>

#include "components/binds.hpp"
#include "components/class_editor.hpp"
#include "components/game_state.hpp"
#include "components/menu.hpp"
#include "core/bytes.hpp"
#include "core/text.hpp"
#include "core/vector.hpp"
#include "game/command.hpp"
#include "game/game.hpp"
#include "game/level.hpp"
#include "game/player.hpp"
#include "game/structs/server.hpp"
#include "game/structs/shared.hpp"
#include "plan.hpp"
#include "settings.hpp"

namespace crystal {
    namespace {
        struct Axes {
            Vector Settings::Location::* vector;
            std::array<const char*, 3> labels;
            gui::menu::Range range;
        };

        constexpr auto axes = std::to_array<Axes>({
            {
                .vector = &Settings::Location::origin,
                .labels = {"X", "Y", "Z"},
                .range = {
                    .min = -65536.0f,
                    .max = 65536.0f,
                    .step = 1.0f,
                },
            },
            {
                .vector = &Settings::Location::angles,
                .labels = {"Pitch", "Yaw", "Roll"},
                .range = {
                    .min = -180.0f,
                    .max = 180.0f,
                    .step = 1.0f,
                },
            },
        });

        template<typename Binds>
        [[nodiscard]] std::vector<gui::menu::Row> location_rows() {
            const std::string map{level::map_name()};
            std::vector<gui::menu::Row> rows{};
            rows.emplace_back("Save", gui::menu::Action{.run = Binds::save_location});

            if (not saved_on_map(&Settings::Map::location)) {
                return rows;
            }

            rows.emplace_back("Load", gui::menu::Action{.run = Binds::load_location});

            for (const auto& [vector, labels, range] : axes) {
                for (const auto& [index, label] : labels | std::views::enumerate) {
                    auto value = gui::menu::bound<float>(
                        stored_settings(),
                        [map, vector, slot = static_cast<std::size_t>(index)](auto& all) -> auto& {
                            return (all.maps.at(map).location.value().*vector)[slot];
                        }
                    );

                    rows.emplace_back(
                        label,
                        gui::menu::Slider{
                            .value = std::move(value),
                            .range = range,
                        }
                    );
                }
            }

            return rows;
        }

        [[nodiscard]] gui::menu::Row fov_row() {
            const auto& fov = dvar::at("cg_fov");
            const auto& [narrowest, widest] = fov.domain.floating;

            return {
                "FOV",
                gui::menu::Slider{
                    .value = {
                        .get = [&fov] {
                            return dvar::get<float>(fov);
                        },
                        .set = [](const float degrees) {
                            command::execute(formatted("cg_fov {}", degrees));
                        },
                    },
                    .range = {
                        .min = narrowest,
                        .max = widest,
                        .step = 5.0f,
                    },
                },
            };
        }

        struct Self : Component<Self> {
            struct Hooks {
                static void client_end_frame(const auto next, game::Gentity* const player) {
                    if (player::number(*player) == player::local()) {
                        const auto& [self] = settings<Settings::Self>();

                        player->flags = with_flag(player->flags, game::EntityFlags::god_mode, self.god_mode);
                        player->client->flags = with_flag(player->client->flags, game::ClientFlags::ufo, self.ufo);
                    }

                    next();
                }

                static void pm_weapon_use_ammo(const auto next, game::PlayerState* const ps, auto...) {
                    if (not (player::is_local(*ps) and settings<Settings::Self>()->infinite_ammo)) {
                        next();
                    }
                }
            };

            struct Dvars {
                static void cg_fov(dvar::Definition<dvar::Type::floating>& fov) {
                    fov.limits.max = 160.0f;
                }
            };

            struct Binds {
                [[=binds::crouched]] static void save_location() {
                    player::order(player::local(), [](game::Gentity& self) {
                        save_on_map([&self](Settings::Map& map) {
                            map.location = Settings::Location{
                                .origin = std::to_array(self.client->ps.origin),
                                .angles = std::to_array(self.client->ps.viewangles),
                            };
                        });

                        menu::toast("Location Saved");

                        if (settings<Settings::GameStateOptions>()->save_with_location) {
                            game_state::save(self);
                        }
                    });
                }

                [[=binds::crouched]] static void load_location() {
                    player::order(player::local(), [](game::Gentity& self) {
                        const auto location = saved_on_map(&Settings::Map::location);

                        if (not location) {
                            return menu::toast("No Location");
                        }

                        game::teleport_player(&self, location->origin.data(), location->angles.data());
                        std::ranges::fill(self.client->ps.velocity, 0.0f);

                        if (settings<Settings::GameStateOptions>()->load_with_location) {
                            game_state::load(self);
                        }
                    });
                }
            };

            struct Menu {
                static std::vector<gui::menu::Row> self() {
                    auto rows = setting_rows<Settings::Self>();

                    const auto connected = [] {
                        return player::connected(player::local());
                    };

                    rows.push_back(fov_row());
                    rows.push_back(gui::menu::submenu("Location", connected, location_rows<Binds>, menu::disconnected));
                    rows.push_back(gui::menu::submenu("Game State", connected, game_state::rows, menu::disconnected));
                    rows.push_back(class_editor::row());

                    return rows;
                }
            };
        };
    }
}
