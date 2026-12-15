cmake_minimum_required(VERSION 3.20)
project(lab6_variant19 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/W4 /utf-8)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

add_library(bank bank.cpp registry.cpp)
target_include_directories(bank PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
add_executable(lab6 main.cpp)
target_link_libraries(lab6 PRIVATE bank)

find_package(GTest QUIET)
if(NOT GTest_FOUND)
    include(FetchContent)
    FetchContent_Declare(googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG v1.15.2
    )
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)
endif()

enable_testing()
add_executable(lab6_tests tests.cpp)
target_link_libraries(lab6_tests PRIVATE bank GTest::gtest_main)
include(GoogleTest)
gtest_discover_tests(lab6_tests)
