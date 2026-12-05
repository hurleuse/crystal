include_guard(GLOBAL)
include(FetchContent)

FetchContent_Declare(
    imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG v1.93.0
    GIT_SHALLOW ON
)

FetchContent_MakeAvailable(imgui)

add_library(
    imgui
    STATIC
    EXCLUDE_FROM_ALL
        ${imgui_SOURCE_DIR}/imgui.cpp
        ${imgui_SOURCE_DIR}/imgui_draw.cpp
        ${imgui_SOURCE_DIR}/imgui_tables.cpp
        ${imgui_SOURCE_DIR}/imgui_widgets.cpp
        ${imgui_SOURCE_DIR}/misc/cpp/imgui_stdlib.cpp
)

add_library(imgui::imgui ALIAS imgui)

target_include_directories(
    imgui
    SYSTEM
    PUBLIC
        ${imgui_SOURCE_DIR}
        ${imgui_SOURCE_DIR}/misc/cpp
)

target_compile_options(
    imgui
    PRIVATE
        -w
)

# imgui::<name>, ImGui's own backend for one platform or graphics API (win32, dx11, ...), linked with the system
# libraries it needs. Whoever uses the backend asks for it, so nothing else builds or links it.
function(imgui_backend name)
    if(TARGET imgui_${name})
        return()
    endif()

    FetchContent_GetProperties(imgui SOURCE_DIR source)

    add_library(imgui_${name} STATIC EXCLUDE_FROM_ALL ${source}/backends/imgui_impl_${name}.cpp)
    add_library(imgui::${name} ALIAS imgui_${name})

    target_include_directories(
        imgui_${name}
        SYSTEM
        PUBLIC
            ${source}/backends
    )

    target_compile_options(
        imgui_${name}
        PRIVATE
            -w
    )

    target_link_libraries(
        imgui_${name}
        PUBLIC
            imgui::imgui
            ${ARGN}
    )
endfunction()
