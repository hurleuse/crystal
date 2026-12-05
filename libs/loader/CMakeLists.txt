# The loader is one object and not an archive, because the thread-local slot in src/loader.cpp has to lead the TLS
# block of the executable and the linker fills that block in link order. Named as a link option, the object comes
# before the executable's own objects in whatever links crystal::loader.
add_library(crystal_loader_object OBJECT src/loader.cpp)

crystal_target(crystal_loader_object PRELUDE include/loader/prelude.hpp)

target_include_directories(
    crystal_loader_object
    PRIVATE
        include
)

target_link_libraries(
    crystal_loader_object
    PRIVATE
        crystal::core
)

set(loader_object $<FILTER:$<TARGET_OBJECTS:crystal_loader_object>,INCLUDE,[.]obj$>)

add_library(crystal_loader INTERFACE)
add_library(crystal::loader ALIAS crystal_loader)

add_dependencies(crystal_loader crystal_loader_object)

target_include_directories(
    crystal_loader
    INTERFACE
        include
)

target_link_libraries(
    crystal_loader
    INTERFACE
        crystal::core
)

target_link_options(
    crystal_loader
    INTERFACE
        ${loader_object}
)

set_property(TARGET crystal_loader PROPERTY INTERFACE_LINK_DEPENDS ${loader_object})

include(mod/mod.cmake)

crystal_tests(
    loader
    PRELUDE include/loader/prelude.hpp
    LINKS crystal::loader
)

# The programs the tests host (tests/guest/): plain executables with nothing of the repository in them, linked at a
# fixed base the way a game is.
foreach(guest guest wide_guest plain_guest)
    add_executable(loader_${guest} tests/guest/${guest}.cpp)

    crystal_target(loader_${guest})

    set_target_properties(
        loader_${guest}
        PROPERTIES
            RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
    )

    target_link_options(
        loader_${guest}
        PRIVATE
            -static
            LINKER:--image-base=0x300000000
            LINKER:--disable-dynamicbase
    )

    add_dependencies(loader_tests loader_${guest})
endforeach()
