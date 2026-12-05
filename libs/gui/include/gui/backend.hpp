#pragma once

#include <imgui.h>

#include "gui/effects.hpp"

namespace crystal::gui {
    struct Capabilities {
        // Without them glass is a flat fill of its tint and shadows are left out.
        bool effects;
    };

    // One graphics API under the canvas. capture and apply are called from inside render, by the draw commands a
    // canvas left in the frame.
    class Backend {
    public:
        Backend() = default;
        Backend(const Backend&) = delete;
        Backend& operator=(const Backend&) = delete;
        virtual ~Backend() = default;

        [[nodiscard]] virtual Capabilities capabilities() const = 0;
        virtual void begin_frame() = 0;
        virtual void render(ImDrawData& frame) = 0;
        virtual void capture() = 0;
        virtual void apply(const effects::Effect& effect) = 0;
    };
}
