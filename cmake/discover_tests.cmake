# Run after a test executable is built: asks it for its cases and writes one CTest test for each.
execute_process(
    COMMAND ${executable} --list
    OUTPUT_VARIABLE cases
    RESULT_VARIABLE result
)

if(NOT result EQUAL 0)
    message(FATAL_ERROR "${executable} --list failed: ${result}")
endif()

string(REGEX MATCHALL "[^\r\n]+" cases "${cases}")
set(script "")

foreach(case IN LISTS cases)
    string(APPEND script "add_test([=[${module}.${case}]=] [=[${executable}]=] [=[${case}]=])\n")
    string(APPEND script "set_tests_properties([=[${module}.${case}]=] PROPERTIES LABELS ${module} RESOURCE_LOCK ${module} TIMEOUT 60)\n")
endforeach()

file(WRITE ${output} "${script}")
