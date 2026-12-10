#pragma once

#include <imgui.h>
#include <memory>
#include <windows.h>

#include "gui/backend.hpp"
#include "gui/host/image.hpp"

namespace crystal::gui::host {
    // One graphics API on a window: the gui backend for it and the frame around what that backend draws.
    class Surface {
    public:
        Surface() = default;
        Surface(const Surface&) = delete;
        Surface& operator=(const Surface&) = delete;
        virtual ~Surface() = default;

        [[nodiscard]] virtual gui::Backend& backend() = 0;
        virtual void begin(const ImVec4& clear) = 0;
        [[nodiscard]] virtual Image pixels() = 0;
        virtual void show() = 0;
    };

    enum class Api {
        d3d11,
    };

    // software asks for the API's software rasterizer, which draws the same on every machine.
    [[nodiscard]] std::unique_ptr<Surface> surface(Api api, HWND window, bool software);
}
