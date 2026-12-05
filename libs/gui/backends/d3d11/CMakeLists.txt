imgui_backend(dx11 d3dcompiler)

crystal_library(
    gui_d3d11
    PRELUDE src/prelude.hpp
    PUBLIC crystal::gui
    PRIVATE imgui::dx11
)

crystal_tests(
    gui_d3d11
    PRELUDE
        <gui/prelude.hpp>
        <d3d11.h>
    LINKS crystal::gui_host
)
