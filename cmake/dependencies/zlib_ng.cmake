include_guard(GLOBAL)

block()
    set(BUILD_SHARED_LIBS OFF)
    set(BUILD_TESTING OFF)
    set(ZLIB_COMPAT OFF)
    set(WITH_GZFILEOP OFF)
    set(SKIP_INSTALL_ALL ON)

    crystal_dependency_source(zlib_ng_source zlib_ng CMakeLists.txt)
    add_subdirectory(
        "${zlib_ng_source}"
        "${CMAKE_BINARY_DIR}/third_party/zlib_ng"
        EXCLUDE_FROM_ALL
        SYSTEM
    )
endblock()
