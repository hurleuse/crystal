#include <string_view>
#include <windows.h>

#include "mod.hpp"
#include "plan.hpp"

namespace crystal {
    namespace {
        // The title of the splash screen (Sys_CreateSplashWindow, 0x14054AA80) and of the game window (0x1406317C0).
        constexpr std::string_view stock_title{"Call of Duty Ghosts Multiplayer"};

        struct Window : Component<Window> {
            struct Imports {
                static HWND CreateWindowExA(
                    const DWORD extended_style,
                    const char* const class_name,
                    const char* const title,
                    const DWORD style,
                    const int x,
                    const int y,
                    const int width,
                    const int height,
                    const HWND parent,
                    const HMENU menu,
                    const HINSTANCE instance,
                    void* const parameter
                ) {
                    return ::CreateWindowExA(
                        extended_style,
                        class_name,
                        title != nullptr and title == stock_title ? mod::title : title,
                        style,
                        x,
                        y,
                        width,
                        height,
                        parent,
                        menu,
                        instance,
                        parameter
                    );
                }
            };
        };
    }
}
