#include <imgui.h>
#include <imgui_impl_win32.h>
#include <windows.h>

#include "core/error.hpp"
#include "gui/host/window.hpp"

// imgui_impl_win32.h leaves this declaration to its user.
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND window, UINT message, WPARAM first, LPARAM second);

namespace crystal::gui::host {
    namespace {
        constexpr auto* class_name = L"crystal_gui_host";

        LRESULT CALLBACK handle_message(HWND window, const UINT message, const WPARAM first, const LPARAM second) {
            if (::ImGui_ImplWin32_WndProcHandler(window, message, first, second) != 0) {
                return 1;
            }

            if (message == WM_DESTROY) {
                ::PostQuitMessage(0);

                return 0;
            }

            return ::DefWindowProcW(window, message, first, second);
        }
    }

    Window::Window(const wchar_t* const title, const int width, const int height, const bool visible) {
        WNDCLASSEXW description{};
        description.cbSize = sizeof(WNDCLASSEXW);
        description.lpfnWndProc = handle_message;
        description.hInstance = ::GetModuleHandleW(nullptr);
        description.hCursor = ::LoadCursorA(nullptr, IDC_ARROW);
        description.lpszClassName = class_name;

        RECT area{
            .left = 0,
            .top = 0,
            .right = width,
            .bottom = height,
        };

        ::RegisterClassExW(&description);
        ::AdjustWindowRect(&area, WS_OVERLAPPEDWINDOW, FALSE);

        handle_ = checked<NonNull>(::CreateWindowExW(
            0u,
            class_name,
            title,
            WS_OVERLAPPEDWINDOW,
            CW_USEDEFAULT,
            CW_USEDEFAULT,
            area.right - area.left,
            area.bottom - area.top,
            nullptr,
            nullptr,
            description.hInstance,
            nullptr
        ));

        ImGui_ImplWin32_Init(handle_);

        if (visible) {
            ::ShowWindow(handle_, SW_SHOWDEFAULT);
        }
    }

    Window::~Window() {
        ImGui_ImplWin32_Shutdown();
        ::DestroyWindow(handle_);
    }

    HWND Window::handle() const {
        return handle_;
    }

    Frame Window::frame() const {
        RECT client{};
        POINT cursor{};

        checked<LastError>(::GetClientRect(handle_, &client));
        ::GetCursorPos(&cursor);
        ::ScreenToClient(handle_, &cursor);

        return {
            .size = {static_cast<float>(client.right), static_cast<float>(client.bottom)},
            .cursor = {static_cast<float>(cursor.x), static_cast<float>(cursor.y)},
            .focused = ::GetForegroundWindow() == handle_,
        };
    }

    bool Window::pump() {
        MSG message{};
        bool open{true};

        while (::PeekMessageW(&message, nullptr, 0u, 0u, PM_REMOVE) != 0) {
            ::TranslateMessage(&message);
            ::DispatchMessageW(&message);
            open = open and message.message != WM_QUIT;
        }

        ImGui_ImplWin32_NewFrame();

        return open;
    }
}
