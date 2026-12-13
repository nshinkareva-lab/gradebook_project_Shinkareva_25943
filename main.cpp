#include <iostream>

#include "grade.h"
#include "student.h"
#include "subject.h"

int main() {
    Student student(1, "Anna Ivanova", "25943");
    Subject subject(1, "OOP");
    Grade grade(student.getId(), subject.getId(), 5);

    std::cout << student.getId() << ": "
              << student.getName() << ", group "
              << student.getGroup() << '\n';

    std::cout << subject.getId() << ": "
              << subject.getName() << '\n';

    std::cout << "Student " << grade.getStudentId()
              << ", subject " << grade.getSubjectId()
              << ", grade " << grade.getValue() << '\n';

    return 0;
}