#pragma once

#include <windows.h>

#include "gui/overlay.hpp"

namespace crystal::gui::host {
    // A top-level window whose messages feed the ImGui context it is created under.
    class Window {
    public:
        Window(const wchar_t* title, int width, int height, bool visible);
        Window(const Window&) = delete;
        Window& operator=(const Window&) = delete;
        ~Window();

        [[nodiscard]] HWND handle() const;
        [[nodiscard]] Frame frame() const;

        // Handles the messages that arrived; false once the window was closed.
        [[nodiscard]] static bool pump();

    private:
        HWND handle_;
    };
}
