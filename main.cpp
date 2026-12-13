#include <exception>
#include <iomanip>
#include <iostream>
#include <string>

#include "report_factory.h"
#include "storage.h"

void printReport(const ReportFactory& factory, const Journal& journal) {
    for (const ReportRow& row : factory.build(journal)) {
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

int main(int argc, char* argv[]) {
    const FileJournalStorage file("data/demo.txt");
    const JournalStorage& storage = file;

    try {
        if (argc == 2 && std::string(argv[1]) == "--demo") {
            Journal journal;
            journal.addStudent(Student(1, "Anna Ivanova", "25943"));
            journal.addStudent(Student(2, "Ivan Petrov", "25943"));
            journal.addSubject(Subject(1, "OOP"));
            journal.addGrade(Grade(1, 1, 5));
            journal.addGrade(Grade(1, 1, 4));

            storage.save(journal);
            std::cout << "Saved to data/demo.txt\n";
            return 0;
        }

        const Journal journal = storage.load();
        const StudentReportFactory studentFactory;
        const SubjectReportFactory subjectFactory;

        std::cout << "By student\n";
        printReport(studentFactory, journal);

        std::cout << "\nBy subject\n";
        printReport(subjectFactory, journal);
    } catch (const std::exception& error) {
        std::cerr << "Journal error: " << error.what() << '\n';
        return 1;
    }

    return 0;
}