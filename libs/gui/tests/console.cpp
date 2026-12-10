#include <array>
#include <cstddef>
#include <imgui.h>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "core/cstring_view.hpp"
#include "core/log.hpp"
#include "core/text.hpp"
#include "gui/console.hpp"
#include "stage.hpp"
#include "testing/testing.hpp"

namespace crystal {
    namespace {
        struct Told {
            std::vector<std::string> ran{};
            int queries{};

            gui::Console console{{
                .prompt = "Test>",
                .branding = "Test ",
                .entries = [this] {
                    ++queries;

                    return std::vector<gui::Console::Match>{
                        {
                            .name = "cg_fov",
                            .value = "65",
                            .detail = "Field of view",
                            .kind = gui::Console::MatchKind::dvar,
                        },
                        {
                            .name = "cg_fovScale",
                            .value = "1",
                            .detail = "FOV scale",
                            .kind = gui::Console::MatchKind::dvar,
                        },
                        {
                            .name = "map",
                            .kind = gui::Console::MatchKind::command,
                        },
                        {
                            .name = "quit",
                            .kind = gui::Console::MatchKind::command,
                        },
                        {
                            .name = "set",
                            .kind = gui::Console::MatchKind::command,
                        },
                    };
                },
                .arguments = [](const gui::Console::Context& context) -> std::vector<gui::Console::Match> {
                    if (context.command == "set" and context.arg_index == 1uz) {
                        return {
                            {
                                .name = "cg_fov",
                                .value = "65",
                                .kind = gui::Console::MatchKind::dvar,
                            },
                            {
                                .name = "cg_fovScale",
                                .value = "1",
                                .kind = gui::Console::MatchKind::dvar,
                            },
                        };
                    }

                    if (context.command == "map" and context.arg_index == 1uz) {
                        return {
                            {
                                .name = "mp_prisonbreak",
                                .value = "Prison Break",
                                .kind = gui::Console::MatchKind::argument,
                            },
                            {
                                .name = "mp_strikezone",
                                .value = "Strikezone",
                                .kind = gui::Console::MatchKind::argument,
                            },
                        };
                    }

                    if (context.command == "cg_fov" and context.arg_index == 1uz) {
                        return {
                            {
                                .name = "65",
                                .value = "current, default",
                                .kind = gui::Console::MatchKind::argument,
                            },
                        };
                    }

                    return {};
                },
                .show_argument_list = [](const std::string_view command, const std::size_t arg_index) {
                    return not (command == "map" and arg_index == 1uz);
                },
                .dvar_info = [](const CStringView name) -> std::optional<gui::Console::DvarInfo> {
                    if (iequals(name, "cg_fov")) {
                        return gui::Console::DvarInfo{
                            .name = "cg_fov",
                            .value = "65",
                            .reset = "65",
                            .description = "Field of view",
                            .domain = "Domain is any number from 65 to 120",
                        };
                    }

                    return std::nullopt;
                },
                .command_name = [](const CStringView name) -> std::optional<std::string> {
                    return iequals(name, "quit") ? std::optional<std::string>{"quit"} : std::nullopt;
                },
                .append_space = [](const std::string_view command, const std::size_t arg_index) {
                    return arg_index == 1uz and command == "set";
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

            void enter(const std::string_view line) {
                stage.type(line);
                stage.press(ImGuiKey_Enter);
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
                testing::expect(told.console.open(), "open after toggle");
                testing::expect(told.stage.backend.last().indices > 0uz, "the prompt drawn");
                testing::expect(gui::input::claimed_everything(), "everything while open");

                told.stage.press(ImGuiKey_Escape);
                testing::expect(not told.console.open(), "closed after escape");
                testing::expect(not gui::input::claimed_everything(), "nothing but its key once closed");
                testing::expect(withheld(ImGuiKey_GraveAccent), "the toggle key kept after close");
            }

            static void shift_toggle_opens_and_toggles_the_output_window() {
                Told told{};

                told.stage.set(ImGuiKey_LeftShift, true);
                told.stage.press(ImGuiKey_GraveAccent);
                told.stage.set(ImGuiKey_LeftShift, false);

                testing::expect(told.console.open(), "open after shift+toggle");
                const auto expanded_indices = told.stage.backend.last().indices;

                told.stage.set(ImGuiKey_LeftShift, true);
                told.stage.press(ImGuiKey_GraveAccent);
                told.stage.set(ImGuiKey_LeftShift, false);

                testing::expect(told.console.open(), "stays open when output collapses");
                testing::expect(told.stage.backend.last().indices < expanded_indices, "fewer quads without output box");
            }

            static void blank_lines_are_ignored_and_non_empty_lines_run() {
                Told told{};

                told.stage.press(ImGuiKey_GraveAccent);
                told.enter("  cg_fov 90 ");
                told.enter("   ");

                testing::expect_equal(told.ran, std::vector<std::string>{"  cg_fov 90 "});
            }

            static void the_key_that_opens_it_types_nothing() {
                Told told{};

                told.stage.set(ImGuiKey_GraveAccent, true);
                told.stage.type("`");
                told.stage.set(ImGuiKey_GraveAccent, false);
                told.enter("quit");

                testing::expect_equal(told.ran, std::vector<std::string>{"quit"});
            }

            static void cursor_editing_keys_modify_the_buffer_in_place() {
                Told told{};

                told.stage.press(ImGuiKey_GraveAccent);
                told.stage.type("abde");
                told.stage.press(ImGuiKey_LeftArrow);
                told.stage.press(ImGuiKey_LeftArrow);
                told.stage.type("c");
                told.stage.press(ImGuiKey_Home);
                told.stage.press(ImGuiKey_Delete);
                told.stage.press(ImGuiKey_End);
                told.stage.press(ImGuiKey_Backspace);
                told.stage.press(ImGuiKey_Enter);

                testing::expect_equal(told.ran, std::vector<std::string>{"bcd"});
            }

            static void tab_completes_single_match_with_space_and_cycles_multiple_matches() {
                Told told{};

                told.stage.press(ImGuiKey_GraveAccent);
                told.stage.type("qu");
                told.stage.press(ImGuiKey_Tab);
                told.stage.press(ImGuiKey_Enter);

                told.stage.type("cg_f");
                told.stage.press(ImGuiKey_Tab);
                told.stage.press(ImGuiKey_Tab);
                told.stage.press(ImGuiKey_Enter);

                told.stage.type("cg_f");
                told.stage.set(ImGuiKey_LeftShift, true);
                told.stage.press(ImGuiKey_Tab);
                told.stage.set(ImGuiKey_LeftShift, false);
                told.stage.press(ImGuiKey_Enter);

                testing::expect_equal(told.ran, std::vector<std::string>{"quit ", "cg_fovScale", "cg_fovScale"});
            }

            static void tab_completes_arguments_and_semicolon_segments() {
                Told told{};

                told.stage.press(ImGuiKey_GraveAccent);
                told.stage.type("set cg_fovS");
                told.stage.press(ImGuiKey_Tab);
                told.stage.type("1.2; map mp_st");
                told.stage.press(ImGuiKey_Tab);
                told.stage.press(ImGuiKey_Enter);

                testing::expect_equal(told.ran, std::vector<std::string>{"set cg_fovScale 1.2; map mp_strikezone"});
            }

            static void up_and_down_walk_deduplicated_command_history() {
                Told told{};

                told.stage.press(ImGuiKey_GraveAccent);
                told.enter("first");
                told.enter("second");
                told.enter("first");

                told.stage.press(ImGuiKey_UpArrow);
                told.stage.press(ImGuiKey_Enter);

                told.stage.press(ImGuiKey_UpArrow);
                told.stage.press(ImGuiKey_UpArrow);
                told.stage.press(ImGuiKey_Enter);

                told.stage.press(ImGuiKey_UpArrow);
                told.stage.press(ImGuiKey_DownArrow);
                told.stage.press(ImGuiKey_Enter);

                testing::expect_equal(told.ran, std::vector<std::string>{"first", "second", "first", "first", "second"});
            }

            static void ctrl_c_clears_input_history_and_log() {
                Told told{};

                told.stage.press(ImGuiKey_GraveAccent);
                told.enter("first");
                told.stage.type("draft");

                told.stage.set(ImGuiKey_LeftCtrl, true);
                told.stage.press(ImGuiKey_C);
                told.stage.set(ImGuiKey_LeftCtrl, false);

                told.stage.press(ImGuiKey_UpArrow);
                told.stage.press(ImGuiKey_Enter);

                testing::expect_equal(told.ran, std::vector<std::string>{"first"});
                log::read([](const log::Lines& lines) {
                    testing::expect(lines.empty(), "log cleared by ctrl+c");
                });
            }

            static void matches_are_cached_while_input_is_unchanged() {
                Told told{};

                told.stage.press(ImGuiKey_GraveAccent);
                told.stage.type("cg");
                const auto after_type = told.queries;
                told.stage.frame();
                told.stage.frame();

                testing::expect_equal(told.queries, after_type);
            }

            static void clear_defers_state_reset_to_the_next_frame() {
                Told told{};

                told.stage.press(ImGuiKey_GraveAccent);
                told.enter("first");
                told.stage.type("draft");

                told.console.clear();
                told.stage.frame();
                told.stage.press(ImGuiKey_UpArrow);
                told.stage.press(ImGuiKey_Enter);

                testing::expect_equal(told.ran, std::vector<std::string>{"first"});
            }

            static void same_frame_typing_and_enter_keeps_the_typed_character() {
                Told told{};

                told.stage.press(ImGuiKey_GraveAccent);
                told.stage.type("qui");
                gui::input::post_character(L't');
                gui::input::post_key(ImGuiKey_Enter, true);
                told.stage.frame();
                gui::input::post_key(ImGuiKey_Enter, false);
                told.stage.frame();

                testing::expect_equal(told.ran, std::vector<std::string>{"quit"});
            }
        };
    }
}
