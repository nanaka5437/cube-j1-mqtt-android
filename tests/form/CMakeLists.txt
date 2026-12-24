cmake_minimum_required(VERSION 3.21)
project(CubeJFormTest LANGUAGES CXX)

find_package(Qt6 REQUIRED COMPONENTS Network HttpServer Test)
qt_standard_project_setup(REQUIRES 6.6)
enable_testing()

add_executable(tst_form tst_form.cpp ../../src/CubeJClient.cpp ../../src/CubeJClient.h)
target_include_directories(tst_form PRIVATE ../../src)
target_link_libraries(tst_form PRIVATE Qt6::Network Qt6::HttpServer Qt6::Test)
add_test(NAME form_encoding COMMAND tst_form)
