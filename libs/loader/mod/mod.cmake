# The mod for one game, from the folder that calls this: src/ built into build/bin/<game>/crystal.exe, which runs the
# game's executable inside its own process, and tests/*.cpp built into <game>_tests with the same prelude, embedded
# files and libraries. Every source of the mod sees crystal::mod, the name and version it is built as.
function(crystal_mod game)
    cmake_parse_arguments(PARSE_ARGV 1 arg "" "VERSION;EMBED" "PRELUDE;LINKS")

    set(mod_name crystal)
    set(mod_version ${arg_VERSION})
    string(REPLACE "." "," mod_version_fields ${arg_VERSION}.0)
    set(mod_icon ${CMAKE_CURRENT_FUNCTION_LIST_DIR}/crystal.ico)
    set(generated ${CMAKE_CURRENT_BINARY_DIR}/${game}_mod)

    configure_file(${CMAKE_CURRENT_FUNCTION_LIST_DIR}/mod.hpp.in ${generated}/mod.hpp @ONLY)
    configure_file(${CMAKE_CURRENT_FUNCTION_LIST_DIR}/resources.rc.in ${generated}/resources.rc @ONLY)

    file(
        GLOB_RECURSE sources
        CONFIGURE_DEPENDS
        src/*.cpp
    )

    add_executable(
        ${game}
        WIN32
        ${sources}
        ${generated}/resources.rc
    )

    crystal_executable(
        ${game}
        PRELUDE
            ${arg_PRELUDE}
            ${generated}/mod.hpp
        EMBED ${arg_EMBED}
    )

    set_target_properties(
        ${game}
        PROPERTIES
            OUTPUT_NAME ${mod_name}
            RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin/${game}
    )

    target_include_directories(
        ${game}
        PRIVATE
            src
    )

    target_link_libraries(
        ${game}
        PRIVATE
            crystal::loader
            ${arg_LINKS}
    )

    crystal_tests(
        ${game}
        PRELUDE ${arg_PRELUDE}
        LINKS
            crystal::loader
            ${arg_LINKS}
        EMBED ${arg_EMBED}
    )

    target_include_directories(
        ${game}_tests
        PRIVATE
            src
    )
endfunction()
