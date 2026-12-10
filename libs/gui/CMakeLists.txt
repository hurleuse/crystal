include(dependencies/imgui)

crystal_library(
    gui
    PUBLIC
        crystal::core
        imgui::imgui
)

target_compile_definitions(
    crystal_gui
    PUBLIC
        IMGUI_DEFINE_MATH_OPERATORS
)

target_compile_options(
    crystal_gui
    PRIVATE
        "--embed-dir=${PROJECT_SOURCE_DIR}/third_party/fonts"
)

add_subdirectory(backends/null)
add_subdirectory(backends/d3d11)
add_subdirectory(host)

crystal_tests(
    gui
    LINKS crystal::gui_null
)
