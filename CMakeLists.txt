cmake_minimum_required(VERSION 3.20)
project(Gradebook LANGUAGES CXX)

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