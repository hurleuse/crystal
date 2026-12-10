#pragma once

#include <imgui.h>
#include <memory>
#include <string>

#include "gui/input.hpp"
#include "gui/menu/settings.hpp"
#include "gui/theme.hpp"

namespace crystal::gui::menu {
    struct Tint {
        [[=Range{
            .min = 0.0f,
            .max = 255.0f,
            .step = 5.0f,
        }]] int red = 30;
        [[=Range{
            .min = 0.0f,
            .max = 255.0f,
            .step = 5.0f,
        }]] int green = 45;
        [[=Range{
            .min = 0.0f,
            .max = 255.0f,
            .step = 5.0f,
        }]] int blue = 195;
    };

    struct Style {
        [[=Range{
            .min = 0.0f,
            .max = 1920.0f,
            .step = 10.0f,
        }]] int x = 1400;
        [[=Range{
            .min = 0.0f,
            .max = 1080.0f,
            .step = 10.0f,
        }]] int y = 350;
        [[=Range{
            .min = 50.0f,
            .max = 200.0f,
            .step = 5.0f,
        }]] int size = 100;
        [[
            =Caption{"Corner Radius"},
            =Range{
                .min = 0.0f,
                .max = 32.0f,
                .step = 1.0f,
            }
        ]] int rounding = 8;
        Tint color;
        Font font = Font::segoe;
        bool animated = true;
    };

    struct Controls {
        input::Binding toggle = {{ImGuiKey_Insert}, {ImGuiKey_GamepadL2, ImGuiKey_GamepadR3}};
        input::Binding up = {{ImGuiKey_UpArrow}, {ImGuiKey_GamepadDpadUp}};
        input::Binding down = {{ImGuiKey_DownArrow}, {ImGuiKey_GamepadDpadDown}};
        input::Binding left = {{ImGuiKey_LeftArrow}, {ImGuiKey_GamepadDpadLeft}};
        input::Binding right = {{ImGuiKey_RightArrow}, {ImGuiKey_GamepadDpadRight}};
        input::Binding select = {{ImGuiKey_Enter}, {ImGuiKey_GamepadFaceLeft}};
        input::Binding back = {{ImGuiKey_Backspace}, {ImGuiKey_GamepadR3}};
    };

    // What a menu keeps from one frame to the next.
    struct State;

    // Pages of rows, opened and browsed with the keys of its controls, and a line of text under them for a toast.
    // A style and controls are settings like any other: Style and Controls are parts a mod puts in its own.
    class Menu {
    public:
        explicit Menu(Source root);
        Menu(const Menu&) = delete;
        Menu& operator=(const Menu&) = delete;
        ~Menu();

        // Set changed when an external update may have changed the open page's rows.
        void frame(const Controls& controls, const Style& style, bool changed = false);

        // Shows a line for three seconds. From any thread.
        void toast(std::string text);

    private:
        std::unique_ptr<State> state_;
    };
}
