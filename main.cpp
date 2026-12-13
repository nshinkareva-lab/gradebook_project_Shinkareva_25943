#include <iostream>

#include "student.h"

int main() {
    Student student(1, "Anna Ivanova", "25943");

    std::cout << student.getId() << ": "
              << student.getName() << ", group "
              << student.getGroup() << '\n';

    return 0;
}