#pragma once

#include <imgui.h>
#include <variant>

// What a canvas asks its backend to paint. A backend's shaders read these as their uniforms, so they name the fields:
// box.center is box_center.
namespace crystal::gui::effects {
    struct Box {
        ImVec2 center;
        ImVec2 half_size;
        float radius;
    };

    struct Shadow {
        ImVec4 color;
        Box box;
        float sigma;
        Box cut;
    };

    struct Glass {
        ImVec4 tint;
        Box box;
        float bevel;
        float refraction;
        float opacity;
        ImVec2 viewport;
        Box cut;
        float sheen;
    };

    using Effect = std::variant<Shadow, Glass>;
}
