#include "gui/console.hpp"
#include "stage.hpp"

namespace crystal {
    namespace {
        struct Told {
            std::vector<std::string> ran{};
            std::vector<std::string> asked{};

            gui::Console console{{
                .matching = [this](const std::string_view word) {
                    asked.emplace_back(word);

                    return std::vector<std::string>{"fov", "fov_scale"}
                        | std::views::filter([word](const std::string& name) {
                            return name.starts_with(word);
                        })
                        | std::ranges::to<std::vector>();
                },
                .described = [](const std::string_view name) {
                    return name == "fov" ? std::vector<std::string>{"65", "default 65"} : std::vector<std::string>{};
                },
                .run = [this](const CStringView line) {
                    ran.emplace_back(line.c_str());
                },
            }};

            tested::Stage stage{[this] {
                console.frame();
            }};

            Told() {
                stage.frame();
            }

            // The prompt takes a frame to have the keyboard again after a line.
            void enter(const std::string_view line) {
                stage.type(line);
                stage.press(ImGuiKey_Enter);
                stage.frame();
            }
        };

        [[nodiscard]] bool withheld(const gui::input::Key key) {
            return gui::input::claimed(key, std::array{key});
        }

        struct Console : testing::Suite<Console> {
            static void closed_it_claims_its_key_alone_and_open_it_claims_everything() {
                Told told{};

                testing::expect_equal(told.stage.backend.last().indices, 0uz);
                testing::expect(withheld(ImGuiKey_GraveAccent), "the toggle key while closed");
                testing::expect(not withheld(ImGuiKey_W), "other keys left to the game");

                told.stage.press(ImGuiKey_GraveAccent);
                testing::expect(told.stage.backend.last().indices > 0uz, "the prompt drawn");
                testing::expect(gui::input::claimed_everything(), "everything while open");

                told.stage.press(ImGuiKey_Escape);
                told.stage.frame();
                testing::expect(not gui::input::claimed_everything(), "nothing but its key once closed");
            }

            static void an_entered_line_is_run_trimmed_and_an_empty_one_is_not() {
                Told told{};

                told.stage.press(ImGuiKey_GraveAccent);
                told.stage.frame();
                told.enter("  fov 90 ");
                told.enter("   ");

                testing::expect_equal(told.ran, std::vector<std::string>{"fov 90"});
            }

            static void the_key_that_opens_it_types_nothing() {
                Told told{};

                told.stage.set(ImGuiKey_GraveAccent, true);
                told.stage.type("`");
                told.stage.set(ImGuiKey_GraveAccent, false);
                told.stage.frame();
                told.enter("quit");

                testing::expect_equal(told.ran, std::vector<std::string>{"quit"});
            }

            static void tab_completes_the_word_to_the_best_match_and_keeps_the_rest() {
                Told told{};

                told.stage.press(ImGuiKey_GraveAccent);
                told.stage.frame();
                told.stage.type("fo 90");
                told.stage.press(ImGuiKey_Tab);
                told.stage.press(ImGuiKey_Enter);

                testing::expect_equal(told.ran, std::vector<std::string>{"fov 90"});
            }

            static void matches_are_asked_for_when_the_word_changes() {
                Told told{};

                told.stage.press(ImGuiKey_GraveAccent);
                told.stage.frame();
                told.stage.type("fo");
                told.stage.frame();
                told.stage.frame();

                testing::expect_equal(told.asked, std::vector<std::string>{"f", "fo"});
            }

            static void up_brings_back_what_was_entered_and_down_walks_the_matches() {
                Told told{};

                told.stage.press(ImGuiKey_GraveAccent);
                told.stage.frame();
                told.enter("first");
                told.stage.press(ImGuiKey_UpArrow);
                told.enter("");
                told.stage.type("fov");
                told.stage.press(ImGuiKey_DownArrow);
                told.stage.press(ImGuiKey_DownArrow);
                told.stage.press(ImGuiKey_Enter);

                testing::expect_equal(told.ran, std::vector<std::string>{"first", "first", "fov_scale"});
            }
        };
    }
}
