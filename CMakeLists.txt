cmake_minimum_required(VERSION 3.20)
project(Gradebook LANGUAGES CXX)

option(GRADEBOOK_COVERAGE "Measure line coverage with GCC" OFF)

add_library(gradebook_core STATIC
    student.cpp
    subject.cpp
    grade.cpp
    journal.cpp
    report.cpp
    report_factory.cpp
    storage.cpp
)

target_compile_features(gradebook_core PUBLIC cxx_std_17)
target_include_directories(gradebook_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")

if(GRADEBOOK_COVERAGE)
    if(NOT CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        message(FATAL_ERROR "Coverage requires GCC")
    endif()
    target_compile_options(gradebook_core PRIVATE --coverage -O0 -g)
    target_link_options(gradebook_core INTERFACE --coverage)
endif()

add_executable(gradebook main.cpp)
target_link_libraries(gradebook PRIVATE gradebook_core)

if(WIN32)
    add_executable(gradebook_gui WIN32 window.cpp)
    target_compile_definitions(gradebook_gui PRIVATE UNICODE _UNICODE)
    target_link_libraries(gradebook_gui PRIVATE gradebook_core comctl32 shell32 gdi32)
    if(MINGW)
        target_link_options(gradebook_gui PRIVATE -municode)
    endif()
endif()

include(CTest)

if(BUILD_TESTING)
    find_package(GTest QUIET)
    if(NOT GTest_FOUND)
        include(FetchContent)
        set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
        FetchContent_Declare(googletest
            URL https://github.com/google/googletest/archive/refs/tags/v1.17.0.tar.gz
        )
        FetchContent_MakeAvailable(googletest)
    endif()

    add_executable(gradebook_tests tests/journal_tests.cpp)
    target_link_libraries(gradebook_tests PRIVATE gradebook_core GTest::gtest_main)

    include(GoogleTest)
    gtest_discover_tests(gradebook_tests DISCOVERY_MODE PRE_TEST)
endif()