#include <imgui.h>
#include <ranges>
#include <string>
#include <variant>
#include <vector>

#include "core/config.hpp"
#include "gui/menu/menu.hpp"
#include "stage.hpp"
#include "testing/testing.hpp"

namespace crystal {
    namespace {
        using namespace gui::menu;

        enum class Flavor {
            plain,
            frosted,
        };

        struct Sound {
            bool muted;
            [[=Range{0.0f, 10.0f, 1.0f}]] int volume = 5;
        };

        struct Tested {
            struct Look {
                [[=Caption{"Glass Kind"}]] Flavor flavor;
                [[=hidden]] int seen;
                std::string name = "crystal";
                Sound sound;
            };

            Look look;
            Style style;
        };

        [[nodiscard]] std::vector<std::string> labels(const std::vector<Row>& rows) {
            return rows | std::views::transform(&Row::label) | std::ranges::to<std::vector>();
        }

        struct SettingRows : testing::Suite<SettingRows> {
            static void a_part_has_a_row_for_each_field_that_is_not_hidden() {
                config::Live<Tested> live{};
                const auto listed = rows<Tested::Look>(live);

                testing::expect_equal(labels(listed), std::vector<std::string>{"Glass Kind", "Name", "Sound"});
                testing::expect(std::holds_alternative<Choice>(listed[0].control), "an enumeration is a choice");
                testing::expect(std::holds_alternative<Text>(listed[1].control), "a string is a text");
                testing::expect(std::holds_alternative<Submenu>(listed[2].control), "a struct is a submenu");
            }

            static void a_row_edits_the_live_settings_and_shows_what_they_hold() {
                config::Live<Tested> live{};
                const auto muted = row<^^Sound::muted>(live);
                const auto& toggle = std::get<Toggle>(muted.control);

                testing::expect_equal(muted.label, "Muted");
                testing::expect(not toggle.state.get(), "unset at first");

                toggle.state.set(true);
                testing::expect(live.snapshot()->look.sound.muted, "the edit in the settings");

                live.edit([](Sound& sound) {
                    sound.muted = false;
                });

                testing::expect(not toggle.state.get(), "an edit from elsewhere in the row");
            }

            static void the_rows_of_a_part_work_a_menu() {
                config::Live<Tested> live{};

                Menu menu{[&] {
                    return Page{"Tested", rows<Sound>(live)};
                }};

                tested::Stage stage{[&] {
                    const auto& [style] = live.view<Style>();

                    menu.frame({}, style);
                }};

                stage.frame();
                stage.press(ImGuiKey_Insert);
                stage.press(ImGuiKey_Enter);
                stage.press(ImGuiKey_DownArrow);
                stage.press(ImGuiKey_RightArrow);

                const auto& [sound] = live.view<Sound>();

                testing::expect(sound.muted, "the toggle selected");
                testing::expect_equal(sound.volume, 6);
            }
        };
    }
}
