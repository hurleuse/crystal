include(dependencies/safetyhook)

crystal_library(
    memory
    PUBLIC
        crystal::core
        safetyhook::safetyhook
)

crystal_tests(
    memory
    PRELUDE include/memory/prelude.hpp
    LINKS crystal::memory
)
