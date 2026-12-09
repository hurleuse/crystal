add_library(crystal_warnings INTERFACE)
add_library(crystal::warnings ALIAS crystal_warnings)

target_compile_options(
    crystal_warnings
    INTERFACE
        -Wall
        -Wextra
        -Wpedantic
        -Wconversion
        -Wsign-conversion
        -Wshadow
        -Wnon-virtual-dtor
        -Wold-style-cast
        -Wcast-align
        -Wnull-dereference
        -Wdouble-promotion
        -Wformat=2
        -Wvla
        -Wduplicated-cond
        -Wduplicated-branches
        -Wlogical-op
        -Wuseless-cast
        -Wsuggest-override
        $<$<COMPILE_LANGUAGE:CXX>:-Woverloaded-virtual=2>
        $<$<COMPILE_LANGUAGE:CXX>:-Wmismatched-tags>
)

target_link_options(
    crystal_warnings
    INTERFACE
        LINKER:--no-undefined
        LINKER:--fatal-warnings
)
