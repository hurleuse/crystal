#include <string>

#include "core/config.hpp"
#include "core/config_json.hpp"
#include "core/files.hpp"
#include "testing/testing.hpp"

namespace crystal {
    namespace {
        struct Sample {
            struct Nested {
                bool enabled;
                std::string name = "stock";
            };

            int count = 3;
            Nested nested;
        };

        struct Config : testing::Suite<Config> {
            static void a_file_that_does_not_exist_gives_the_defaults() {
                const config::Stored<Sample> stored{"sample.json"};

                testing::expect_equal(stored.snapshot()->count, 3);
                testing::expect_equal(stored.snapshot()->nested.name, "stock");
            }

            static void an_edit_of_a_part_is_saved_and_read_back() {
                config::Stored<Sample> stored{"sample.json"};

                stored.edit([](Sample::Nested& nested) {
                    nested.enabled = true;
                    nested.name = "edited";
                });

                stored.sync();

                const config::Stored<Sample> reread{"sample.json"};
                const auto& [nested] = reread.view<Sample::Nested>();

                testing::expect(nested.enabled, "the saved flag");
                testing::expect_equal(nested.name, "edited");
                testing::expect_equal(reread.snapshot()->count, 3);
            }

            static void live_settings_start_as_the_defaults_and_keep_a_snapshot_whole() {
                config::Live<Sample> live{};
                const auto before = live.snapshot();

                live.edit([](Sample& sample) {
                    sample.count = 8;
                });

                testing::expect_equal(before->count, 3);
                testing::expect_equal(live.snapshot()->count, 8);
            }

            [[=testing::Panics{"broken.json is malformed"}]] static void a_file_that_is_not_what_the_type_reads_panics() {
                files::write("broken.json", R"({"count": )");

                const config::Stored<Sample> stored{"broken.json"};
            }

            static void keys_the_type_does_not_have_are_ignored() {
                files::write("sample.json", R"({"count": 9, "removed_setting": true})");

                const config::Stored<Sample> stored{"sample.json"};

                testing::expect_equal(stored.snapshot()->count, 9);
            }
        };
    }
}
