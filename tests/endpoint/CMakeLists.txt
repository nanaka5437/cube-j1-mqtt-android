cmake_minimum_required(VERSION 3.21)
project(ConfigEndpointTest LANGUAGES CXX)

find_package(Qt6 REQUIRED COMPONENTS Quick QuickControls2 Network Test)
qt_standard_project_setup(REQUIRES 6.6)
add_executable(config_endpoint_test
    tst_endpoint.cpp
    ../../src/CubeJClient.cpp
    ../../src/DeviceDiscovery.cpp
    ../../src/ThemeController.cpp
)
target_include_directories(config_endpoint_test PRIVATE ../../src)
target_link_libraries(config_endpoint_test PRIVATE Qt6::Quick Qt6::QuickControls2 Qt6::Network Qt6::Test)

enable_testing()
add_test(NAME config_endpoint COMMAND config_endpoint_test -platform offscreen)
