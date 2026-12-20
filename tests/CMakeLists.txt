cmake_minimum_required(VERSION 3.21)
project(SmartAutoDeafenTests CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(core_tests core_tests.cpp ../src/core/Core.cpp)

enable_testing()
add_test(NAME core_tests COMMAND core_tests)
