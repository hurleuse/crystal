find_package(Python3 3.10 REQUIRED COMPONENTS Interpreter)

add_test(
    NAME tools.asm_slice
    COMMAND Python3::Interpreter tools/tests/test_asm_slice.py
    WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}
)

set_tests_properties(
    tools.asm_slice
    PROPERTIES
        LABELS tools
)
