#include <functional>
#include <tuple>
#include <variant>

#include "gui/canvas.hpp"
#include "gui/null/backend.hpp"
#include "gui/overlay.hpp"
#include "testing/testing.hpp"

namespace crystal {
    namespace {
        using gui::Canvas;

        constexpr gui::Rounded panel{{{100.0f, 100.0f}, {400.0f, 200.0f}}, 8.0f};
        constexpr gui::Finish finish{gui::theme::surface, 0.0f};

        struct Drawn {
            gui::Context context{};
            gui::null::Backend backend;

            explicit Drawn(const gui::Capabilities capabilities = {.effects = true}) : backend{capabilities} {}

            [[nodiscard]] gui::null::Recorded after(const std::function_ref<void(const Canvas&)> paint) {
                const gui::Frame frame{
                    .size = {1920.0f, 1080.0f},
                    .cursor = {},
                    .focused = true,
                    .step = 1.0f / 60.0f,
                };

                context.present(backend, frame, [&paint] {
                    paint(Canvas::screen());
                });

                return backend.last();
            }
        };

        void paint_nothing(const Canvas&) {}

        void paint_fill(const Canvas& canvas) {
            canvas.fill(panel, gui::theme::accent);
        }

        void paint_glass(const Canvas& canvas) {
            canvas.capture();
            canvas.glass(panel, finish);
        }

        struct NullBackend : testing::Suite<NullBackend> {
            static void a_fill_is_recorded_as_the_indices_it_draws() {
                Drawn drawn{};

                testing::expect_equal(drawn.after(paint_nothing).indices, 0uz);
                testing::expect(drawn.after(paint_fill).indices > 0uz, "the fill's triangles");
            }

            static void glass_is_recorded_as_a_capture_and_an_effect() {
                Drawn drawn{};
                const auto [indices, captures, applied] = drawn.after(paint_glass);

                testing::expect_equal(captures, 1uz);
                testing::expect_equal(applied.size(), 1uz);
                testing::expect(std::holds_alternative<gui::effects::Glass>(applied.front()), "the glass");
            }

            static void a_frame_forgets_the_one_before() {
                Drawn drawn{};

                std::ignore = drawn.after(paint_glass);

                const auto [indices, captures, applied] = drawn.after(paint_nothing);

                testing::expect_equal(captures, 0uz);
                testing::expect(applied.empty(), "nothing applied");
            }

            static void without_effects_glass_reaches_it_as_a_fill() {
                Drawn drawn{{.effects = false}};
                const auto [indices, captures, applied] = drawn.after(paint_glass);

                testing::expect(not drawn.backend.capabilities().effects, "the capabilities it was made with");
                testing::expect_equal(captures, 0uz);
                testing::expect(applied.empty(), "no effect");
                testing::expect(indices > 0uz, "the flat fill");
            }
        };
    }
}
