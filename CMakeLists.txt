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

include(CheckCXXSourceCompiles)
include(CMakePushCheckState)
block()
    set(CMAKE_CXX_STANDARD 26)
    set(CMAKE_CXX_EXTENSIONS OFF)
    set(CMAKE_CXX_STANDARD_REQUIRED ON)
    set(CMAKE_CXX_SCAN_FOR_MODULES OFF)
    cmake_push_check_state(RESET)
    set(CMAKE_REQUIRED_FLAGS "-freflection")
    check_cxx_source_compiles([=[
        #include <inplace_vector>
        #include <meta>

        struct Sample { int value; };

        consteval int sum() {
            static constexpr auto fields = std::define_static_array(
                std::meta::nonstatic_data_members_of(^^Sample, std::meta::access_context::current())
            );
            std::inplace_vector<int, 1> values;
            constexpr Sample sample{42};
            template for (constexpr auto field : fields) {
                values.push_back(sample.[:field:]);
            }
            return values.front();
        }

        static_assert(sum() == 42);
        int main() {}
    ]=] CRYSTAL_HAS_CXX26_REFLECTION)
    cmake_pop_check_state()
endblock()
if(NOT CRYSTAL_HAS_CXX26_REFLECTION)
    message(FATAL_ERROR "The selected C++ compiler and standard library cannot build the project's C++26 reflection probe.")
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
include(dependencies/local)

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
