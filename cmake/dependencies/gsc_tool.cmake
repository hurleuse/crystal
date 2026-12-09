include_guard(GLOBAL)

crystal_dependency_source(gsc_tool_source gsc_tool src/gsc/compiler.cpp)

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
    "${gsc_tool_source}/src/gsc/*.cpp"
    "${gsc_tool_source}/src/gsc/common/*.cpp"
    "${gsc_tool_source}/src/utils/*.cpp"
)

list(FILTER sources EXCLUDE REGEX "/utils/zlib[.]cpp$")

gsc_library(xsk_gsc ${sources})
add_library(xsk::gsc ALIAS xsk_gsc)

target_include_directories(
    xsk_gsc
    SYSTEM
    PUBLIC
        "${gsc_tool_source}/include"
)

# xsk::gsc_<engine>, the script compiler's tables for one engine (iw6_pc, s1_pc, ...). A mod asks for the engine of its
# game, so no mod carries another's.
function(gsc_engine engine)
    if(TARGET xsk_gsc_${engine})
        return()
    endif()

    crystal_dependency_source(source gsc_tool src/gsc/engine/${engine}.cpp)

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
