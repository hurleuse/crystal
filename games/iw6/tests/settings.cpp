#include "core/config_json.hpp"
#include "gui/json.hpp"
#include "settings.hpp"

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
        };
    }
}
