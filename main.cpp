#include <iostream>
#include <stdexcept>

#include "journal.h"

int main() {
    Journal journal;

    journal.addStudent(Student(1, "Anna Ivanova", "25943"));
    journal.addSubject(Subject(1, "OOP"));
    journal.addGrade(Grade(1, 1, 5));

    const Grade& grade = journal.getGrades().front();
    const Student* student = journal.findStudent(grade.getStudentId());
    const Subject* subject = journal.findSubject(grade.getSubjectId());

    std::cout << student->getName() << ", "
              << subject->getName() << ": "
              << grade.getValue() << '\n';

    try {
        journal.addGrade(Grade(99, 1, 4));
    } catch (const std::invalid_argument& error) {
        std::cout << error.what() << '\n';
    }

    std::cout << "Grades in journal: " << journal.getGrades().size() << '\n';

    return 0;
}