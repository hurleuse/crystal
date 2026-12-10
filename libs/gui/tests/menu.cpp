#include <algorithm>
#include <array>
#include <imgui.h>
#include <memory>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include "gui/menu/menu.hpp"
#include "stage.hpp"
#include "testing/testing.hpp"

namespace crystal {
    namespace {
        using namespace gui::menu;

        const Style still = [] {
            Style style{};
            style.animated = false;

            return style;
        }();

        struct Shown {
            std::vector<Row> rows;

            Menu menu{[this] {
                return Page{"Tested", rows};
            }};

            tested::Stage stage;

            explicit Shown(std::vector<Row> listed, const gui::Capabilities capabilities = {.effects = true})
                : rows{std::move(listed)}, stage{
                    [this] {
                        menu.frame({}, still);
                    },
                    capabilities,
                } {
                stage.frame();
            }
        };

        template<typename T>
        [[nodiscard]] bool painted(const std::vector<gui::effects::Effect>& applied) {
            return std::ranges::any_of(applied, [](const gui::effects::Effect& effect) {
                return std::holds_alternative<T>(effect);
            });
        }

        struct Menu : testing::Suite<Menu> {
            static void a_choice_recovers_an_unknown_value_and_accepts_an_empty_list() {
                int value{99};
                const std::array options{Option<int>{1, "First"}, Option<int>{2, "Second"}};
                Shown shown{{
                    {"Choice", choice(bound(value), options)},
                    {"Empty", choice(bound(value), std::array<Option<int>, 0>{})},
                }};
                shown.stage.press(ImGuiKey_Insert);
                shown.stage.press(ImGuiKey_RightArrow);
                testing::expect_equal(value, 1);
                shown.stage.press(ImGuiKey_DownArrow);
                shown.stage.press(ImGuiKey_RightArrow);
                testing::expect_equal(value, 1);
            }

            static void duplicate_prefix_tree_names_yield_one_row() {
                const std::array names{std::string{"a_b"}, std::string{"a_b"}};
                const auto rows = prefix_tree(names, [](const std::string&) {});

                testing::expect_equal(rows.size(), 1uz);
                testing::expect_equal(rows.front().label, "a_b");
            }

            static void the_toggle_key_opens_the_menu_as_glass_over_a_capture() {
                Shown shown{{{"Row", Action{[] {}}}}};

                testing::expect(shown.stage.backend.last().applied.empty(), "nothing painted while closed");

                shown.stage.press(ImGuiKey_Insert);

                const auto& [indices, captures, applied] = shown.stage.backend.last();

                testing::expect_equal(captures, 1uz);
                testing::expect(painted<gui::effects::Glass>(applied), "glass");
                testing::expect(painted<gui::effects::Shadow>(applied), "shadows");
                testing::expect(indices > 0uz, "text and shapes");
            }

            static void a_backend_without_effects_still_gets_the_menu() {
                Shown shown{{{"Row", Action{[] {}}}}, {.effects = false}};

                shown.stage.press(ImGuiKey_Insert);

                const auto& [indices, captures, applied] = shown.stage.backend.last();

                testing::expect_equal(captures, 0uz);
                testing::expect(applied.empty(), "no effects");
                testing::expect(indices > 0uz, "the flat menu");
            }

            static void select_flips_a_toggle() {
                bool flag{};
                Shown shown{{{"Flag", Toggle{bound(flag)}}}};

                shown.stage.press(ImGuiKey_Insert);
                shown.stage.press(ImGuiKey_Enter);
                testing::expect(flag, "the flag set");

                shown.stage.press(ImGuiKey_Enter);
                testing::expect(not flag, "the flag cleared");
            }

            static void down_moves_to_the_next_row_and_wraps() {
                std::vector<int> ran{};

                const auto runs = [&](const int row) {
                    return Action{[&ran, row] {
                        ran.push_back(row);
                    }};
                };

                Shown shown{{{"First", runs(1)}, {"Second", runs(2)}}};

                shown.stage.press(ImGuiKey_Insert);
                shown.stage.press(ImGuiKey_DownArrow);
                shown.stage.press(ImGuiKey_Enter);
                shown.stage.press(ImGuiKey_DownArrow);
                shown.stage.press(ImGuiKey_Enter);

                testing::expect_equal(ran, std::vector{2, 1});
            }

            static void left_and_right_step_a_slider_within_its_range() {
                float value{9.0f};
                Shown shown{{{"Value", Slider{bound(value), {0.0f, 10.0f, 1.0f}}}}};

                shown.stage.press(ImGuiKey_Insert);
                shown.stage.press(ImGuiKey_RightArrow);
                shown.stage.press(ImGuiKey_RightArrow);
                testing::expect_equal(value, 10.0f);

                shown.stage.press(ImGuiKey_LeftArrow);
                testing::expect_equal(value, 9.0f);
            }

            static void a_submenu_is_entered_and_left() {
                int ran{};

                Shown shown{{submenu("More", [&] {
                    return std::vector<Row>{{"Inner", Action{[&] {
                        ++ran;
                    }}}};
                })}};

                shown.stage.press(ImGuiKey_Insert);
                shown.stage.press(ImGuiKey_Enter);
                shown.stage.press(ImGuiKey_Enter);
                testing::expect_equal(ran, 1);

                shown.stage.press(ImGuiKey_Backspace);
                shown.stage.press(ImGuiKey_Backspace);
                shown.stage.frame();
                testing::expect_equal(shown.stage.backend.last().captures, 0uz);
            }

            static void additional_rows_are_available_after_a_toggle() {
                bool expanded{};
                bool ran{};
                Shown shown{{submenu("Options", [&] {
                    std::vector<Row> rows{{"Expand", Toggle{bound(expanded)}}};

                    if (expanded) {
                        rows.emplace_back("Extra", Action{[&] { ran = true; }});
                    }

                    return rows;
                })}};

                shown.stage.press(ImGuiKey_Insert);
                shown.stage.press(ImGuiKey_Enter);
                shown.stage.press(ImGuiKey_Enter);
                shown.stage.press(ImGuiKey_DownArrow);
                shown.stage.press(ImGuiKey_Enter);
                testing::expect(ran, "the newly revealed action ran");
            }

            static void a_deferred_save_reveals_load_in_the_open_submenu() {
                bool saving{};
                bool loaded{};
                bool changed{};
                std::vector<Row> rows{{"Save", Action{[&] { saving = true; }}}};
                gui::menu::Menu menu{[&] {
                    return Page{"Self", {submenu("Location", [&] { return rows; })}};
                }};
                tested::Stage stage{[&] {
                    menu.frame({}, still, std::exchange(changed, false));
                }};

                stage.frame();
                stage.press(ImGuiKey_Insert);
                stage.press(ImGuiKey_Enter);
                stage.press(ImGuiKey_Enter);
                testing::expect(saving, "save requested");

                rows.emplace_back("Load", Action{[&] { loaded = true; }});
                changed = true;
                stage.press(ImGuiKey_DownArrow);
                stage.press(ImGuiKey_Enter);
                testing::expect(loaded, "load available when the save finished");
            }

            static void a_page_with_deferred_edits_reads_fresh_values_on_reopen() {
                float server{};
                float pending{};
                bool changed{};
                gui::menu::Menu menu{[&] {
                    const auto value = std::make_shared<float>(server);
                    const Bound<float> field{
                        .get = [value] { return *value; },
                        .set = [&, value](const float next) { pending = *value = next; },
                    };

                    return Page{"Player", {{"Rank", Slider{field, {0.0f, 10.0f, 1.0f}}}}, false};
                }};
                tested::Stage stage{[&] { menu.frame({}, still, std::exchange(changed, false)); }};

                stage.frame();
                stage.press(ImGuiKey_Insert);
                stage.press(ImGuiKey_RightArrow);
                changed = true;
                stage.press(ImGuiKey_RightArrow);
                testing::expect_equal(pending, 2.0f);

                stage.press(ImGuiKey_Insert);
                server = 7.0f;
                stage.press(ImGuiKey_Insert);
                stage.press(ImGuiKey_RightArrow);
                testing::expect_equal(pending, 8.0f);
            }

            static void typed_text_is_accepted_on_confirm() {
                std::string name{"ab"};
                Shown shown{{{"Name", Text{bound(name), 4uz}}}};

                shown.stage.press(ImGuiKey_Insert);
                shown.stage.press(ImGuiKey_Enter);
                shown.stage.press(ImGuiKey_Backspace);
                shown.stage.type("xyz!");
                testing::expect_equal(name, "ab");

                shown.stage.press(ImGuiKey_Enter);
                testing::expect_equal(name, "axyz");
            }

            static void a_key_row_takes_the_next_chord() {
                gui::input::Binding binding{{ImGuiKey_F1}, {ImGuiKey_GamepadFaceUp}};
                Shown shown{{{"Key", Keys{bound(binding)}}}};

                shown.stage.press(ImGuiKey_Insert);
                shown.stage.press(ImGuiKey_Enter);
                shown.stage.press(ImGuiKey_F9);

                testing::expect_equal(binding, gui::input::Binding{{ImGuiKey_GamepadFaceUp}, {ImGuiKey_F9}});
            }

            static void the_menu_claims_its_keys_and_typing_claims_them_all() {
                std::string name{};
                Shown shown{{{"Name", Text{bound(name), 4uz}}}};

                const auto withheld = [](const gui::input::Key key) {
                    return gui::input::claimed(key, std::array{key});
                };

                testing::expect(withheld(ImGuiKey_Insert), "the toggle key while closed");
                testing::expect(not withheld(ImGuiKey_Enter), "select left to the game while closed");

                shown.stage.press(ImGuiKey_Insert);
                testing::expect(withheld(ImGuiKey_Enter), "select while open");
                testing::expect(not withheld(ImGuiKey_W), "other keys left to the game");

                shown.stage.press(ImGuiKey_Enter);
                testing::expect(withheld(ImGuiKey_W), "every key while typing");
                testing::expect(gui::input::claimed_everything(), "the mouse and the text too");
            }

            static void a_toast_is_shown_while_the_menu_is_closed() {
                Shown shown{{{"Row", Action{[] {}}}}};

                testing::expect_equal(shown.stage.backend.last().indices, 0uz);

                shown.menu.toast("Saved");
                shown.stage.frame();

                const auto& [indices, captures, applied] = shown.stage.backend.last();

                testing::expect_equal(captures, 1uz);
                testing::expect(painted<gui::effects::Glass>(applied), "its glass");
                testing::expect(indices > 0uz, "its text");
            }

            static void two_menus_keep_their_own_place() {
                int first{};
                int second{};

                gui::menu::Menu one{[&] {
                    return Page{"One", {{"Row", Action{[&] {
                        ++first;
                    }}}}};
                }};

                gui::menu::Menu other{[&] {
                    return Page{"Other", {{"Row", Action{[&] {
                        ++second;
                    }}}}};
                }};

                Controls apart{};
                apart.toggle = {{ImGuiKey_F2}};
                apart.select = {{ImGuiKey_F3}};

                tested::Stage stage{[&] {
                    one.frame({}, still);
                    other.frame(apart, still);
                }};

                stage.frame();
                stage.press(ImGuiKey_Insert);
                stage.press(ImGuiKey_Enter);
                testing::expect_equal(first, 1);
                testing::expect_equal(second, 0);

                stage.press(ImGuiKey_F2);
                stage.press(ImGuiKey_F3);
                testing::expect_equal(second, 1);
            }
        };
    }
}
