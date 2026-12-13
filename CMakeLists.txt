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