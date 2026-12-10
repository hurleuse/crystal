#include <imgui.h>
#include <tuple>

#include "core/config.hpp"
#include "gui/host/scene.hpp"
#include "gui/input.hpp"
#include "gui/null/backend.hpp"
#include "gui/overlay.hpp"
#include "testing/testing.hpp"

namespace crystal {
    namespace {
        struct Shown {
            gui::Context context{};
            gui::null::Backend backend{};
            config::Live<gui::host::Settings> settings{};
            gui::host::Scene scene{settings};

            [[nodiscard]] gui::null::Recorded frame() {
                const gui::Frame shown{
                    .size = {1920.0f, 1080.0f},
                    .cursor = {},
                    .focused = true,
                    .step = 1.0f / 60.0f,
                };

                context.present(backend, shown, [this] {
                    scene.frame();
                });

                return backend.last();
            }

            void press(const gui::input::Key key) {
                gui::input::post_key(key, true);
                std::ignore = frame();
                gui::input::post_key(key, false);
                std::ignore = frame();
            }
        };

        struct HarnessScene : testing::Suite<HarnessScene> {
            static void the_backdrop_is_drawn_alone_until_the_menu_key_is_pressed() {
                Shown shown{};
                const auto closed = shown.frame();

                testing::expect(closed.indices > 0uz, "a backdrop");
                testing::expect(closed.applied.empty(), "no menu yet");

                shown.press(ImGuiKey_Insert);

                testing::expect(not shown.frame().applied.empty(), "the menu's glass and shadows");
            }

            static void a_row_of_the_menu_changes_the_settings_it_was_given() {
                Shown shown{};

                shown.press(ImGuiKey_Insert);
                shown.press(ImGuiKey_Enter);
                shown.press(ImGuiKey_Enter);

                const auto& [samples] = shown.settings.view<gui::host::Samples>();

                testing::expect(not samples.toggle, "the first control flipped");
            }
        };
    }
}
