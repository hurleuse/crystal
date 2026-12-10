#pragma once

#include <imgui.h>
#include <optional>
#include <string>

#include "core/config.hpp"
#include "gui/console.hpp"
#include "gui/menu/menu.hpp"

namespace crystal::gui::host {
    enum class Flavor {
        plain,
        frosted,
        tinted,
    };

    struct Samples {
        bool toggle = true;
        [[=menu::Range{
            .min = 0.0f,
            .max = 100.0f,
            .step = 5.0f,
        }]] int whole = 40;
        [[=menu::Range{
            .min = 0.0f,
            .max = 1.0f,
            .step = 0.05f,
        }]] float fraction = 0.5f;
        Flavor choice;
        [[=menu::Caption{"Optional Choice"}]] std::optional<Flavor> optional;
        std::string text = "crystal";
        input::Binding keys = {{ImGuiKey_F5}};
    };

    struct Backdrop {
        [[=menu::Range{
            .min = 0.0f,
            .max = 4.0f,
            .step = 0.25f,
        }]] float speed = 1.0f;
        [[=menu::Range{
            .min = 0.0f,
            .max = 40.0f,
            .step = 1.0f,
        }]] int shapes = 14;
        bool text = true;
    };

    struct Settings {
        menu::Style style;
        menu::Controls controls;
        Samples samples;
        Backdrop backdrop;
    };

    // Everything the library draws: a backdrop busy enough to show blur and refraction, a menu with a row of every
    // kind, and a console. What the menu changes is in the settings it is given, which the caller keeps or not.
    class Scene {
    public:
        explicit Scene(config::Live<Settings>& settings);

        void frame();

    private:
        [[nodiscard]] menu::Page root();

        config::Live<Settings>& settings_;
        menu::Menu menu_;
        Console console_;
    };
}
