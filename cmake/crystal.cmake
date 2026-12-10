include(hardening)
include(warnings)

# One linker for everyone: the order of a mod's components is the order it lays their sections out in.
find_program(lld ld.lld REQUIRED)

set(CRYSTAL_CONSTEXPR_OPS_LIMIT 67108864 CACHE STRING "Maximum GCC operations in one C++ constant evaluation")

# The language and warnings for every target built from the repository's own code.
function(crystal_target target)
    set_target_properties(
        ${target}
        PROPERTIES
            CXX_STANDARD 26
            CXX_EXTENSIONS OFF
            CXX_STANDARD_REQUIRED ON
            COMPILE_WARNING_AS_ERROR ON
    )

    target_compile_options(
        ${target}
        PRIVATE
            $<$<COMPILE_LANGUAGE:CXX>:-freflection>
            $<$<COMPILE_LANGUAGE:CXX>:-fconstexpr-ops-limit=${CRYSTAL_CONSTEXPR_OPS_LIMIT}>
    )

    target_link_libraries(
        ${target}
        PRIVATE
            crystal::hardening
            crystal::warnings
    )
endfunction()

# The library crystal::<name> of the folder that calls this: include/ is its interface and the .cpp files under src/ are
# its sources.
# A folder without sources is a header-only library.
function(crystal_library name)
    cmake_parse_arguments(PARSE_ARGV 1 arg "" "" "PUBLIC;PRIVATE")

    set(target crystal_${name})

    file(
        GLOB_RECURSE sources
        CONFIGURE_DEPENDS
        src/*.cpp
    )

    if(sources)
        add_library(${target} STATIC ${sources})
        crystal_target(${target})
        set(interface PUBLIC)
    else()
        add_library(${target} INTERFACE)
        set(interface INTERFACE)
    endif()

    add_library(crystal::${name} ALIAS ${target})

    target_include_directories(
        ${target}
        ${interface}
            include
    )

    target_link_libraries(
        ${target}
        ${interface}
            ${arg_PUBLIC}
    )

    if(arg_PRIVATE)
        target_link_libraries(
            ${target}
            PRIVATE
                ${arg_PRIVATE}
        )
    endif()
endfunction()

# What every executable is: linked statically, in build/bin, holding the files under EMBED (files::embedded, which is
# empty without one).
function(crystal_executable target)
    cmake_parse_arguments(PARSE_ARGV 1 arg "" "EMBED" "")

    crystal_target(${target})

    set(embedded_files "")
    set(embedded_arrays "")
    set(embedded_rows "")

    if(arg_EMBED)
        cmake_path(ABSOLUTE_PATH arg_EMBED NORMALIZE)

        file(
            GLOB_RECURSE embedded_files
            CONFIGURE_DEPENDS
            RELATIVE ${arg_EMBED}
            ${arg_EMBED}/*
        )

        target_compile_options(
            ${target}
            PRIVATE
                --embed-dir=${arg_EMBED}
        )
    endif()

    set(index 0)
    foreach(file IN LISTS embedded_files)
        set(name "asset_${index}")
        string(APPEND embedded_arrays
            "        constexpr unsigned char ${name}_bytes[] = {\n"
            "#embed \"${file}\" suffix(,)\n"
            "            0\n        };\n"
            "        constexpr auto ${name} = std::bit_cast<std::array<char, sizeof ${name}_bytes>>(${name}_bytes);\n\n"
        )
        string(APPEND embedded_rows "            Embedded{\"${file}\", {${name}.data(), ${name}.size() - 1}},\n")
        math(EXPR index "${index} + 1")
    endforeach()

    list(LENGTH embedded_files embedded_count)
    set(embedded_source ${CMAKE_CURRENT_BINARY_DIR}/${target}_embedded.cpp)

    configure_file(${PROJECT_SOURCE_DIR}/cmake/embedded.cpp.in ${embedded_source} @ONLY)

    target_sources(
        ${target}
        PRIVATE
            ${embedded_source}
    )

    target_link_options(
        ${target}
        PRIVATE
            -static
            -fuse-ld=lld
    )

    set_target_properties(
        ${target}
        PROPERTIES
            RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
    )
endfunction()

# build/bin/<module>_tests.exe from the tests/*.cpp of the folder that calls this. Each case is a CTest test
# <module>.<Suite>.<case> labelled <module>.
function(crystal_tests module)
    cmake_parse_arguments(PARSE_ARGV 1 arg "" "EMBED" "LINKS")

    set(target ${module}_tests)
    set(cases ${CMAKE_CURRENT_BINARY_DIR}/${target}_cases.cmake)
    set(include ${CMAKE_CURRENT_BINARY_DIR}/${target}_include.cmake)

    file(
        GLOB sources
        CONFIGURE_DEPENDS
        tests/*.cpp
    )

    add_executable(${target} ${sources})

    crystal_executable(${target} EMBED ${arg_EMBED})

    target_link_libraries(
        ${target}
        PRIVATE
            crystal::testing
            ${arg_LINKS}
    )

    add_custom_command(
        TARGET ${target}
        POST_BUILD
        COMMAND
            ${CMAKE_COMMAND}
            -D executable=$<TARGET_FILE:${target}>
            -D module=${module}
            -D output=${cases}
            -P ${PROJECT_SOURCE_DIR}/cmake/discover_tests.cmake
        BYPRODUCTS ${cases}
        VERBATIM
    )

    file(
        WRITE ${include}
        "if(EXISTS \"${cases}\")\n    include(\"${cases}\")\nelse()\n    add_test(${target}_not_built ${target}_not_built)\nendif()\n"
    )

    set_property(DIRECTORY APPEND PROPERTY TEST_INCLUDE_FILES ${include})
endfunction()
