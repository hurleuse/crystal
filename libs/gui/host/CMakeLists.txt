imgui_backend(win32 dwmapi gdi32)

crystal_library(
    gui_host
    PRELUDE src/prelude.hpp
    PUBLIC crystal::gui_d3d11
    PRIVATE
        imgui::win32
        d3d11
)

add_executable(gui_host app/main.cpp)

crystal_executable(gui_host PRELUDE src/prelude.hpp)

target_link_libraries(
    gui_host
    PRIVATE
        crystal::gui_host
)

crystal_tests(
    gui_host
    PRELUDE <gui/prelude.hpp>
    LINKS
        crystal::gui_host
        crystal::gui_null
)
