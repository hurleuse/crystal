include(dependencies/safetyhook)

crystal_library(
    memory
    PUBLIC
        crystal::core
        safetyhook::safetyhook
)

crystal_tests(
    memory
    LINKS crystal::memory
)
