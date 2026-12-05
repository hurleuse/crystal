cmake_minimum_required(VERSION 4.5)

project(crystal LANGUAGES C CXX RC)

if(NOT CMAKE_CXX_COMPILER_ID STREQUAL "GNU" OR CMAKE_CXX_COMPILER_VERSION VERSION_LESS 16.2)
    message(
        FATAL_ERROR
        "The project needs -freflection from GCC 16.2 or later, and ${CMAKE_CXX_COMPILER} is "
        "${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}. The preset's x86_64-w64-mingw32-g++ has to resolve to "
        "the MSYS2 UCRT64 GCC, not to an llvm-mingw Clang: check `which -a x86_64-w64-mingw32-g++`."
    )
endif()

list(APPEND CMAKE_MODULE_PATH ${CMAKE_CURRENT_SOURCE_DIR}/cmake)

set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

find_program(ccache ccache)
if(ccache)
    set(CMAKE_C_COMPILER_LAUNCHER ${ccache})
    set(CMAKE_CXX_COMPILER_LAUNCHER ${ccache})
endif()

enable_testing()

include(crystal)

foreach(library core testing memory component loader gui)
    add_subdirectory(libs/${library})
endforeach()

set(CRYSTAL_GAMES "" CACHE STRING "The games to build mods for; empty builds every folder under games/")

if(CRYSTAL_GAMES)
    set(games ${CRYSTAL_GAMES})
else()
    file(
        GLOB games
        CONFIGURE_DEPENDS
        RELATIVE ${CMAKE_CURRENT_SOURCE_DIR}/games
        games/*/CMakeLists.txt
    )

    list(TRANSFORM games REPLACE "/CMakeLists.txt$" "")
endif()

foreach(game IN LISTS games)
    add_subdirectory(games/${game})
endforeach()

add_subdirectory(tools)
