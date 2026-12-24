cmake_minimum_required(VERSION 3.21)
project(DiscoverySession LANGUAGES CXX)

find_package(Qt6 REQUIRED COMPONENTS Core)
qt_standard_project_setup(REQUIRES 6.6)
enable_testing()

add_executable(tst_discovery tst_discovery.cpp ../../src/DeviceDiscovery.cpp ../../src/DeviceDiscovery.h)
target_include_directories(tst_discovery PRIVATE ../../src)
target_link_libraries(tst_discovery PRIVATE Qt6::Core)
add_test(NAME discovery_session COMMAND tst_discovery)
