imgui_backend(dx11 d3dcompiler)

crystal_library(
    gui_d3d11
    PUBLIC crystal::gui
    PRIVATE imgui::dx11
)

crystal_tests(
    gui_d3d11
    LINKS crystal::gui_host
)
