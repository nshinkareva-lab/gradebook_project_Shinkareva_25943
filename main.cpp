#include <iomanip>
#include <iostream>

#include "report.h"

void printReport(const Report& report, const Journal& journal) {
    for (const ReportRow& row : report.build(journal)) {
        std::cout << row.name << " | grades: " << row.gradeCount
                  << " | average: ";

        if (row.average.has_value()) {
            std::cout << std::fixed << std::setprecision(2)
                      << row.average.value();
        } else {
            std::cout << "-";
        }

        std::cout << '\n';
    }
}

int main() {
    Journal journal;

    journal.addStudent(Student(1, "Anna Ivanova", "25943"));
    journal.addStudent(Student(2, "Ivan Petrov", "25943"));
    journal.addSubject(Subject(1, "OOP"));
    journal.addGrade(Grade(1, 1, 5));
    journal.addGrade(Grade(1, 1, 4));

    StudentReport studentReport;
    SubjectReport subjectReport;

    std::cout << "By student\n";
    printReport(studentReport, journal);

    std::cout << "\nBy subject\n";
    printReport(subjectReport, journal);

    return 0;
}