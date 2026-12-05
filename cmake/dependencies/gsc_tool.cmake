include_guard(GLOBAL)
include(FetchContent)

FetchContent_Declare(
    gsc_tool
    GIT_REPOSITORY https://github.com/xensik/gsc-tool.git
    GIT_TAG 1.6.2
    GIT_SHALLOW ON
    GIT_SUBMODULES ""
    SOURCE_SUBDIR no-upstream-cmake
)

FetchContent_MakeAvailable(gsc_tool)

function(gsc_library target)
    add_library(${target} STATIC EXCLUDE_FROM_ALL ${ARGN})

    set_target_properties(
        ${target}
        PROPERTIES
            CXX_STANDARD 26
            CXX_EXTENSIONS OFF
            CXX_STANDARD_REQUIRED ON
    )

    target_compile_options(
        ${target}
        PRIVATE
            -w
    )
endfunction()

file(
    GLOB sources
    ${gsc_tool_SOURCE_DIR}/src/gsc/*.cpp
    ${gsc_tool_SOURCE_DIR}/src/gsc/common/*.cpp
    ${gsc_tool_SOURCE_DIR}/src/utils/*.cpp
)

list(FILTER sources EXCLUDE REGEX "/utils/zlib[.]cpp$")

gsc_library(xsk_gsc ${sources})
add_library(xsk::gsc ALIAS xsk_gsc)

target_include_directories(
    xsk_gsc
    SYSTEM
    PUBLIC
        ${gsc_tool_SOURCE_DIR}/include
)

# xsk::gsc_<engine>, the script compiler's tables for one engine (iw6_pc, s1_pc, ...). A mod asks for the engine of its
# game, so no mod carries another's.
function(gsc_engine engine)
    if(TARGET xsk_gsc_${engine})
        return()
    endif()

    FetchContent_GetProperties(gsc_tool SOURCE_DIR source)

    file(
        GLOB sources
        ${source}/src/gsc/engine/${engine}.cpp
        ${source}/src/gsc/engine/${engine}_*.cpp
    )

    gsc_library(xsk_gsc_${engine} ${sources})
    add_library(xsk::gsc_${engine} ALIAS xsk_gsc_${engine})

    target_link_libraries(
        xsk_gsc_${engine}
        PUBLIC
            xsk::gsc
    )
endfunction()
