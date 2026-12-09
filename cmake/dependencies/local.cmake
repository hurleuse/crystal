function(crystal_dependency_source output name required_file)
    set(source "${PROJECT_SOURCE_DIR}/third_party/${name}")
    if(NOT EXISTS "${source}/${required_file}")
        message(
            FATAL_ERROR
            "Missing third_party/${name}/${required_file}. Run `git submodule update --init` and "
            "`git -C third_party/zydis submodule update --init` from the repository root."
        )
    endif()

    set(${output} "${source}" PARENT_SCOPE)
endfunction()
