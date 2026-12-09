include_guard(GLOBAL)

crystal_dependency_source(glaze_source glaze CMakeLists.txt)
add_subdirectory(
    "${glaze_source}"
    "${CMAKE_BINARY_DIR}/third_party/glaze"
    EXCLUDE_FROM_ALL
    SYSTEM
)
