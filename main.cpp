#include <iostream>

#include "student.h"
#include "subject.h"

int main() {
    Student student(1, "Anna Ivanova", "25943");
    Subject subject(1, "OOP");

    std::cout << student.getId() << ": "
              << student.getName() << ", group "
              << student.getGroup() << '\n';

    std::cout << subject.getId() << ": "
              << subject.getName() << '\n';

    return 0;
}