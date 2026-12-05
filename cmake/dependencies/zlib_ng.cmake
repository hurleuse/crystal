include_guard(GLOBAL)
include(FetchContent)

block()
    set(BUILD_SHARED_LIBS OFF)
    set(BUILD_TESTING OFF)
    set(ZLIB_COMPAT OFF)
    set(WITH_GZFILEOP OFF)
    set(SKIP_INSTALL_ALL ON)

    FetchContent_Declare(
        zlib_ng
        GIT_REPOSITORY https://github.com/zlib-ng/zlib-ng.git
        GIT_TAG 2.3.3
        GIT_SHALLOW ON
        EXCLUDE_FROM_ALL
        SYSTEM
    )

    FetchContent_MakeAvailable(zlib_ng)
endblock()
