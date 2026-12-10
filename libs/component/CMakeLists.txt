crystal_library(
    component
    PUBLIC crystal::core
)

crystal_tests(
    component
    LINKS crystal::component
)
