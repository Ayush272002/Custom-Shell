cmake_minimum_required(VERSION 3.13)

project(shell)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

enable_testing()
include(FetchContent)

# Readline
FetchContent_Declare(
        readline
        GIT_REPOSITORY https://git.savannah.gnu.org/git/readline.git
        GIT_TAG readline-8.2
)
FetchContent_MakeAvailable(readline)

# GoogleTest
FetchContent_Declare(
        googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG v1.15.0
)
FetchContent_MakeAvailable(googletest)
include(GoogleTest)

# Library with all shell code
file(GLOB_RECURSE SOURCE_FILES CONFIGURE_DEPENDS src/*.cpp)
add_library(shell_lib ${SOURCE_FILES})
target_include_directories(shell_lib PUBLIC include)
target_link_libraries(shell_lib PUBLIC readline)

# Shell executable
add_executable(shell main.cpp)
target_link_libraries(shell PRIVATE shell_lib)

# Tests
file(GLOB_RECURSE TEST_SOURCES tests/*.cpp)

foreach(test_src ${TEST_SOURCES})
    get_filename_component(test_name ${test_src} NAME_WE)
    add_executable(${test_name} ${test_src})
    target_link_libraries(${test_name} PRIVATE shell_lib gtest gtest_main)
    gtest_discover_tests(${test_name})
endforeach()