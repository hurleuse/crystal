#include <functional>
#include <string_view>

#include "gui/canvas.hpp"
#include "stage.hpp"
#include "testing/testing.hpp"

namespace crystal {
    namespace {
        // Text between brackets is not drawn, and what follows a star is drawn in red.
        void starred(const std::string_view line, const std::function_ref<void(gui::Run)> emit) {
            const auto open = line.find('[');
            const auto close = line.find(']');
            const auto star = line.find('*');

            if (open != std::string_view::npos and close != std::string_view::npos) {
                emit({
                    .color = {},
                    .text = line.substr(0uz, open),
                });
                emit({
                    .color = {},
                    .text = line.substr(close + 1uz),
                });

                return;
            }

            if (star != std::string_view::npos) {
                emit({
                    .color = {},
                    .text = line.substr(0uz, star),
                });
                emit({
                    .color = gui::theme::red,
                    .text = line.substr(star + 1uz),
                });

                return;
            }

            gui::unmarked(line, emit);
        }

        [[nodiscard]] float width_of(tested::Stage& stage, float& measured, const std::string_view line) {
            stage.paint = [&measured, line] {
                measured = gui::Canvas::screen().extent(line, gui::Font::geist, 20.0f).x;
            };
            stage.frame();

            return measured;
        }

        struct Text : testing::Suite<Text> {
            static void an_empty_view_has_zero_width() {
                float measured{};
                tested::Stage stage{[] {}};

                testing::expect_equal(width_of(stage, measured, {}), 0.0f);
            }

            static void without_markup_a_line_is_drawn_as_it_is() {
                float measured{};
                tested::Stage stage{[] {}};

                testing::expect(width_of(stage, measured, "ab[cd]") > width_of(stage, measured, "ab"), "every character");
            }

            static void a_line_is_as_wide_as_what_its_markup_leaves_of_it() {
                float measured{};
                tested::Stage stage{[] {}, {.effects = true}, starred};
                const auto bare = width_of(stage, measured, "abef");

                testing::expect(bare > 0.0f, "a width");
                testing::expect_equal(width_of(stage, measured, "ab[cd]ef"), bare);
                testing::expect_equal(width_of(stage, measured, "ab*ef"), bare);
            }

            static void each_run_of_a_line_is_drawn() {
                tested::Stage stage{[] {}, {.effects = true}, starred};

                const auto drawn = [&](const std::string_view line) {
                    stage.paint = [line] {
                        gui::Canvas::screen().text(
                            {100.0f, 100.0f},
                            line,
                            {
                                .font = gui::Font::geist,
                                .size = 20.0f,
                                .color = gui::theme::text,
                            }
                        );
                    };
                    stage.frame();

                    return stage.backend.last().indices;
                };

                const auto whole = drawn("abef");

                testing::expect(whole > 0uz, "the glyphs of the line");
                testing::expect_equal(drawn("ab*ef"), whole);
                testing::expect_equal(drawn("ab[cdcdcd]ef"), whole);
            }
        };
    }
}
