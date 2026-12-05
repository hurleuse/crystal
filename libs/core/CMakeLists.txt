include(dependencies/glaze)

crystal_library(
    core
    PRELUDE include/core/prelude.hpp
    PUBLIC
        glaze::glaze
        stdc++exp
)

target_compile_definitions(
    crystal_core
    PUBLIC
        WIN32_LEAN_AND_MEAN
        NOMINMAX
        GLZ_DISABLE_ALWAYS_INLINE
        GLZ_DEFAULT_OPTIMIZATION_SIZE
)

crystal_tests(
    core
    PRELUDE include/core/prelude.hpp
    EMBED tests/embedded
    LINKS crystal::core
)
