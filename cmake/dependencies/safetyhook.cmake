include_guard(GLOBAL)

block()
    crystal_dependency_source(zydis_source zydis dependencies/zycore/CMakeLists.txt)
    crystal_dependency_source(safetyhook_source safetyhook CMakeLists.txt)

    set(ZYAN_ZYCORE_PATH "${zydis_source}/dependencies/zycore")
    add_subdirectory(
        "${zydis_source}"
        "${CMAKE_BINARY_DIR}/third_party/zydis"
        EXCLUDE_FROM_ALL
        SYSTEM
    )

    # SafetyHook calls find_package even when the in-tree Zydis target already exists.
    set(SAFETYHOOK_FETCH_ZYDIS OFF)
    set(SAFETYHOOK_BUILD_TEST OFF)
    set(Zydis_DIR "${CMAKE_CURRENT_BINARY_DIR}/zydis-package")
    file(CONFIGURE OUTPUT "${Zydis_DIR}/ZydisConfig.cmake" CONTENT "# Zydis is built in this project.\n")
    add_subdirectory(
        "${safetyhook_source}"
        "${CMAKE_BINARY_DIR}/third_party/safetyhook"
        EXCLUDE_FROM_ALL
        SYSTEM
    )
endblock()
