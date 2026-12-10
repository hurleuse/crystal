#pragma once

#include <functional>
#include <imgui.h>
#include <optional>

#include "core/stopwatch.hpp"
#include "gui/backend.hpp"
#include "gui/text.hpp"

namespace crystal::gui {
    struct Frame {
        ImVec2 size;
        ImVec2 cursor;
        bool focused;

        // Seconds since the frame before; measured when absent.
        std::optional<float> step = {};
    };

    // The ImGui context with the theme applied, of which a process has one at a time. A backend is created after it
    // and destroyed before it.
    class Context {
    public:
        explicit Context(Markup markup = unmarked);
        Context(const Context&) = delete;
        Context& operator=(const Context&) = delete;
        ~Context();

        // One frame: the input posted since the last one, paint, then the backend's rendering of what paint drew.
        void present(Backend& backend, const Frame& frame, std::function_ref<void()> paint);

    private:
        Stopwatch watch_{};
    };
}
