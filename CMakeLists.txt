cmake_minimum_required(VERSION 3.16)

project(VirtualFS LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/utf-8)
endif()

add_library(tree_lib INTERFACE)

target_include_directories(tree_lib INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/tree_lib
    ${CMAKE_CURRENT_SOURCE_DIR}
)

find_package(Qt5 REQUIRED COMPONENTS Widgets)

add_executable(app WIN32
    main/main.cpp
    gui/main.cpp
    gui/main_window.cpp
)

target_link_libraries(app PRIVATE
    tree_lib
    Qt5::Widgets
)

add_executable(benchmark
    benchmarks/main.cpp
)

target_link_libraries(benchmark PRIVATE tree_lib)

include(FetchContent)

set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)

FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG v1.15.2
    GIT_SHALLOW TRUE
)

FetchContent_MakeAvailable(googletest)

enable_testing()

add_executable(filesystem_tests
    tests/filesystem/virtual_file_tests.cpp
    tests/filesystem/directory_tests.cpp
    tests/filesystem/virtual_filesystem_basic_tests.cpp
    tests/filesystem/virtual_filesystem_operations_tests.cpp
)

target_link_libraries(filesystem_tests PRIVATE
    tree_lib
    GTest::gtest_main
)

add_executable(search_tests
    tests/search/file_index_tests.cpp
    tests/search/search_tests.cpp
)

target_link_libraries(search_tests PRIVATE
    tree_lib
    GTest::gtest_main
)

include(GoogleTest)

gtest_discover_tests(filesystem_tests)
gtest_discover_tests(search_tests)