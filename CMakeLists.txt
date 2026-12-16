cmake_minimum_required(VERSION 3.16)
project(fulltext_search LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

function(apply_project_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /utf-8 /W4)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endfunction()

add_library(fulltext_core STATIC
    src/collection.cpp
    src/document.cpp
    src/text.cpp
    src/index.cpp
    src/query.cpp
    src/search.cpp
)
target_include_directories(fulltext_core PUBLIC include)
apply_project_warnings(fulltext_core)

add_executable(search src/main.cpp src/menu.cpp)
target_link_libraries(search PRIVATE fulltext_core)
apply_project_warnings(search)

if(MINGW)
    target_link_options(search PRIVATE -static)
endif()

option(BUILD_TESTING "Build GoogleTest tests" ON)
if(BUILD_TESTING)
    include(FetchContent)
    find_package(GTest QUIET)
    if(NOT GTest_FOUND)
        FetchContent_Declare(
            googletest
            URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.tar.gz
            DOWNLOAD_EXTRACT_TIMESTAMP TRUE
        )
        set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
        FetchContent_MakeAvailable(googletest)
    endif()

    enable_testing()
    add_executable(search_tests tests/test_core.cpp)
    target_link_libraries(search_tests PRIVATE fulltext_core GTest::gtest_main)
    apply_project_warnings(search_tests)
    if(MINGW)
        target_link_options(search_tests PRIVATE -static)
    endif()
    include(GoogleTest)
    gtest_discover_tests(search_tests)
endif()
