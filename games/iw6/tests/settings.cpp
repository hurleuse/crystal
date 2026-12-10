#include <string>

#include "core/config.hpp"
#include "core/config_json.hpp"
#include "core/files.hpp"
#include "gui/json.hpp"
#include "settings.hpp"
#include "testing/testing.hpp"

template class crystal::config::Stored<crystal::Settings>;

namespace crystal {
    namespace {
        struct SettingsFile : testing::Suite<SettingsFile> {
            static void an_edit_is_read_back_from_the_file_it_was_saved_to() {
                config::Stored<Settings> stored{"config.json"};

                stored.edit([](Settings::Bots& bots) {
                    bots.frozen = false;
                });

                stored.sync();

                const config::Stored<Settings> reread{"config.json"};
                const auto& [bots] = reread.view<Settings::Bots>();

                testing::expect(not bots.frozen, "the saved edit");
            }

            static void saving_what_was_read_changes_nothing() {
                config::Stored<Settings> defaults{"config.json"};
                defaults.sync();

                const auto saved = files::read("config.json").value();
                config::Stored<Settings> reread{"config.json"};

                reread.edit([](Settings::Bots&) {});
                reread.sync();

                testing::expect(saved.size() > 2uz, "settings in the file");
                testing::expect_equal(files::read("config.json").value(), saved);
            }

            static void player_clan_tag_round_trips_and_defaults_to_unset_when_absent() {
                config::Stored<Settings> stored{"config.json"};

                stored.edit([](Settings::Maps& maps) {
                    maps["mp_prisonbreak"].players[0] = {
                        .name = "Ghost",
                        .clan_tag = "IW6",
                        .rank = 59,
                        .prestige = 10,
                        .team = Settings::Team::allies,
                        .location = {},
                    };
                    maps["mp_prisonbreak"].players[1] = {
                        .name = "Bot",
                        .clan_tag = std::string{},
                        .rank = 0,
                        .prestige = 0,
                        .team = Settings::Team::axis,
                        .location = {},
                    };
                });

                stored.sync();

                const config::Stored<Settings> reread{"config.json"};
                const auto& [maps] = reread.view<Settings::Maps>();
                const auto& map = maps.at("mp_prisonbreak");

                testing::expect_equal(map.players[0]->clan_tag.value(), std::string{"IW6"});
                testing::expect_equal(map.players[1]->clan_tag.value(), std::string{});

                files::write(
                    "legacy.json",
                    R"({"maps":{"mp_prisonbreak":{"players":[{"name":"Old","rank":5,"prestige":2,"location":{"origin":[0,0,0],"angles":[0,0,0]}}]}}})"
                );

                const config::Stored<Settings> legacy{"legacy.json"};
                const auto& [legacy_maps] = legacy.view<Settings::Maps>();
                const auto& old_player = legacy_maps.at("mp_prisonbreak").players[0];

                testing::expect(old_player.has_value(), "legacy player parsed");
                testing::expect(not old_player->clan_tag.has_value(), "missing clan_tag stays unset");
            }
        };
    }
}
