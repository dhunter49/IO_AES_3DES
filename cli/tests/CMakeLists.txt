find_package(Qt6 REQUIRED COMPONENTS Core Test)

add_executable(tst_argumentparsers
    tst_argumentparsers.cpp
    ../argumentParsersAndValidators.cpp
    ../argumentParsersAndValidators.h
)

target_include_directories(tst_argumentparsers PRIVATE
    ..
)

target_link_libraries(tst_argumentparsers PRIVATE
    Qt6::Core
    Qt6::Test
    errors
    crypto
    modes
)

add_test(NAME ArgumentParsersTest COMMAND tst_argumentparsers)

add_executable(tst_cli_integration
    tst_cli_integration.cpp
)

target_link_libraries(tst_cli_integration PRIVATE
    Qt6::Core
    Qt6::Test
)

target_compile_definitions(tst_cli_integration PRIVATE
    CLI_BIN_PATH="$<TARGET_FILE:cli>"
)

add_dependencies(tst_cli_integration cli)

add_test(NAME CliIntegrationTest COMMAND tst_cli_integration)