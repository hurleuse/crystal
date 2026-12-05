include_guard(GLOBAL)
include(FetchContent)

block()
    set(SAFETYHOOK_FETCH_ZYDIS ON)

    FetchContent_Declare(
        safetyhook
        GIT_REPOSITORY https://github.com/hurleuse/safetyhook.git
        GIT_TAG 33b3c7ac612367838ceaf75b668a5bc520d50f34 # fork main: upstream 8cad1a1 plus the hook fixes, no ntdll backend
        EXCLUDE_FROM_ALL
        SYSTEM
    )

    FetchContent_MakeAvailable(safetyhook)
endblock()
