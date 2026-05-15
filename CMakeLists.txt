cmake_minimum_required(VERSION 3.16)
project(tape_sort LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(tape_sort_lib
    src/file_tape.cpp
    src/tape_config.cpp
    src/tape_factory.cpp
    src/tape_merge_sort.cpp
)
target_include_directories(tape_sort_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

add_executable(tape_sort src/main.cpp)
target_link_libraries(tape_sort PRIVATE tape_sort_lib)

include(FetchContent)
FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG v1.14.0
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

enable_testing()
add_executable(tape_sort_tests
    tests/test_file_tape.cpp
    tests/test_tape_merge_sort.cpp
)
target_link_libraries(tape_sort_tests PRIVATE tape_sort_lib GTest::gtest_main)
include(GoogleTest)
gtest_discover_tests(tape_sort_tests)
