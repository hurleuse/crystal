find_package(Python3 3.10 REQUIRED COMPONENTS Interpreter)

# Part of every build, after the executables, so a finding fails the build without holding them back.
add_custom_target(
    lint
    ALL
    COMMAND Python3::Interpreter tools/lint.py
    WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}
    VERBATIM
)

get_property(executables GLOBAL PROPERTY crystal_executables)
add_dependencies(lint ${executables})

add_test(
    NAME tools.lint
    COMMAND Python3::Interpreter tools/lint.py
    WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}
)

add_test(
    NAME tools.lint_rules
    COMMAND Python3::Interpreter tools/lint.py --self-test
    WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}
)

add_test(
    NAME tools.asm_slice
    COMMAND Python3::Interpreter tools/tests/test_asm_slice.py
    WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}
)

set_tests_properties(
    tools.lint
    tools.lint_rules
    tools.asm_slice
    PROPERTIES
        LABELS tools
)
