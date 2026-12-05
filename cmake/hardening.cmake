add_library(crystal_hardening INTERFACE)
add_library(crystal::hardening ALIAS crystal_hardening)

target_compile_definitions(
    crystal_hardening
    INTERFACE
        _GLIBCXX_ASSERTIONS
)

target_link_options(
    crystal_hardening
    INTERFACE
        LINKER:--nxcompat
)
