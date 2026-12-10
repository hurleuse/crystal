#include <imgui.h>

#include "gui/overlay.hpp"
#include "testing/testing.hpp"

namespace crystal {
    namespace {
        struct Overlay : testing::Suite<Overlay> {
            static void a_context_follows_one_that_is_gone() {
                {
                    const gui::Context first{};
                }

                const gui::Context second{};

                testing::expect(ImGui::GetCurrentContext() != nullptr, "a context");
            }

            [[=testing::Panics{"a gui::Context exists already"}]] static void a_second_context_beside_the_first_panics() {
                const gui::Context first{};
                const gui::Context second{};
            }
        };
    }
}
