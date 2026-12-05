crystal_library(
    component
    PUBLIC crystal::core
)

crystal_tests(
    component
    PRELUDE include/component/prelude.hpp
    LINKS crystal::component
)
