#include "gui/input.hpp"
#include "gui/json.hpp"
#include "stage.hpp"

namespace crystal {
    namespace {
        struct Input : testing::Suite<Input> {
            static void a_binding_is_described_by_its_key_names() {
                const gui::input::Binding binding{{ImGuiKey_Insert}, {ImGuiKey_GamepadL2, ImGuiKey_GamepadR3}};

                testing::expect_equal(gui::input::described(binding), "Insert, L2 + R3");
            }

            static void a_key_is_found_by_its_name_in_any_case() {
                testing::expect(gui::input::key_named("insert") == ImGuiKey_Insert, "Insert");
                testing::expect(not gui::input::key_named("no such key"), "no key");
            }

            static void a_posted_modifier_key_is_seen_as_the_key_and_as_the_modifier() {
                bool held{};
                bool modified{};

                tested::Stage stage{[&] {
                    held = ImGui::IsKeyDown(ImGuiKey_RightShift);
                    modified = ImGui::GetIO().KeyShift;
                }};

                stage.set(ImGuiKey_RightShift, true);
                testing::expect(held and modified, "down");

                stage.set(ImGuiKey_RightShift, false);
                testing::expect(not held and not modified, "up");
            }

            static void a_posted_mouse_button_and_wheel_reach_the_frame() {
                bool down{};
                float wheel{};

                tested::Stage stage{[&] {
                    down = ImGui::IsMouseDown(ImGuiMouseButton_Right);
                    wheel = ImGui::GetIO().MouseWheel;
                }};

                stage.set(ImGuiKey_MouseRight, true);
                testing::expect(down, "the right button");

                gui::input::post_wheel(2.0f);
                stage.frame();
                testing::expect_equal(wheel, 2.0f);
            }

            static void a_key_is_written_to_json_as_its_name_and_read_back() {
                const std::vector keys{ImGuiKey_F5, ImGuiKey_GamepadDpadUp};
                std::vector<ImGuiKey> reread{};

                const auto text = glz::write_json(keys).value();

                testing::expect_equal(text, R"(["F5","GamepadDpadUp"])");
                testing::expect(not glz::read_json(reread, text), "the names parse");
                testing::expect(reread == keys, "the same keys");
            }
        };
    }
}
