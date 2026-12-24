cmake_minimum_required(VERSION 3.21)
project(CommandErrorsTest LANGUAGES CXX)

find_package(Qt6 REQUIRED COMPONENTS Network Test)
qt_standard_project_setup(REQUIRES 6.6)
enable_testing()

add_executable(tst_command_errors tst_command_errors.cpp ../../src/CubeJClient.cpp ../../src/CubeJClient.h)
target_include_directories(tst_command_errors PRIVATE ../../src)
target_link_libraries(tst_command_errors PRIVATE Qt6::Network Qt6::Test)
add_test(NAME command_errors COMMAND tst_command_errors)
