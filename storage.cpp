#include "storage.h"

#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <string>

namespace {

constexpr char format[] = "GRADEBOOK 2";
constexpr char previousFormat[] = "GRADEBOOK 1";

void requireEnd(std::istringstream& record) {
    record >> std::ws;
    if (!record.eof()) {
        throw std::runtime_error("Extra data in journal record");
    }
}

}

FileJournalStorage::FileJournalStorage(const std::filesystem::path& path)
    : path_(path) {
}

Journal FileJournalStorage::load() const {
    Journal journal;

    if (!std::filesystem::exists(path_)) {
        return journal;
    }

    std::ifstream input(path_);
    std::string line;

    if (!std::getline(input, line) || (line != format && line != previousFormat)) {
        throw std::runtime_error("Could not read the journal format");
    }

    while (std::getline(input, line)) {
        std::istringstream record(line);
        char type = '\0';
        int id = 0;

        if (!(record >> type >> id)) {
            throw std::runtime_error("Invalid journal record");
        }

        if (type == 'S') {
            std::string name;
            std::string group;

            if (!(record >> std::quoted(name) >> std::quoted(group))) {
                throw std::runtime_error("Invalid student record");
            }

            requireEnd(record);
            journal.addStudent(Student(id, name, group));
        } else if (type == 'D') {
            std::string name;

            if (!(record >> std::quoted(name))) {
                throw std::runtime_error("Invalid subject record");
            }

            requireEnd(record);
            journal.addSubject(Subject(id, name));
        } else if (type == 'G') {
            int subjectId = 0;
            int value = 0;

            if (!(record >> subjectId >> value)) {
                throw std::runtime_error("Invalid grade record");
            }

            std::string date;
            record >> std::ws;
            if (!record.eof() && !(record >> date)) {
                throw std::runtime_error("Invalid grade date");
            }

            requireEnd(record);
            journal.addGrade(Grade(id, subjectId, value, date));
        } else {
            throw std::runtime_error("Unknown journal record type");
        }
    }

    if (input.bad() || !input.eof()) {
        throw std::runtime_error("Could not finish reading the journal");
    }

    return journal;
}

void FileJournalStorage::save(const Journal& journal) const {
    if (path_.has_parent_path()) {
        std::filesystem::create_directories(path_.parent_path());
    }

    std::filesystem::path temporary = path_;
    temporary += ".tmp";

    try {
        std::ofstream output(temporary);
        output << format << '\n';

        for (const Student& student : journal.getStudents()) {
            output << 'S' << ' ' << student.getId()
                   << ' ' << std::quoted(student.getName())
                   << ' ' << std::quoted(student.getGroup()) << '\n';
        }

        for (const Subject& subject : journal.getSubjects()) {
            output << 'D' << ' ' << subject.getId()
                   << ' ' << std::quoted(subject.getName()) << '\n';
        }

        for (const Grade& grade : journal.getGrades()) {
            output << 'G' << ' ' << grade.getStudentId()
                   << ' ' << grade.getSubjectId()
                   << ' ' << grade.getValue();

            if (!grade.getDate().empty()) {
                output << ' ' << grade.getDate();
            }

            output << '\n';
        }

        output.close();
        if (!output) {
            throw std::runtime_error("Could not write the journal");
        }

        std::filesystem::rename(temporary, path_);
    } catch (...) {
        std::error_code ignored;
        std::filesystem::remove(temporary, ignored);
        throw;
    }
}