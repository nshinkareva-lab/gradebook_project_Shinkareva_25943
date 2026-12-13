#include "journal.h"

#include <algorithm>
#include <stdexcept>

void Journal::addStudent(const Student& student) {
    if (student.getId() <= 0 || findStudent(student.getId()) != nullptr) {
        throw std::invalid_argument("Invalid or duplicate student ID");
    }

    students_.push_back(student);
}

void Journal::addSubject(const Subject& subject) {
    if (subject.getId() <= 0 || findSubject(subject.getId()) != nullptr) {
        throw std::invalid_argument("Invalid or duplicate subject ID");
    }

    subjects_.push_back(subject);
}

void Journal::addGrade(const Grade& grade) {
    if (findStudent(grade.getStudentId()) == nullptr) {
        throw std::invalid_argument("Student not found");
    }

    if (findSubject(grade.getSubjectId()) == nullptr) {
        throw std::invalid_argument("Subject not found");
    }

    grades_.push_back(grade);
}

void Journal::removeGrade(std::size_t index) {
    if (index >= grades_.size()) {
        throw std::out_of_range("Grade not found");
    }

    grades_.erase(grades_.begin() + static_cast<std::ptrdiff_t>(index));
}

const Student* Journal::findStudent(int id) const {
    const std::vector<Student>::const_iterator found =
        std::find_if(students_.begin(), students_.end(),
                     [id](const Student& student) {
                         return student.getId() == id;
                     });

    if (found == students_.end()) {
        return nullptr;
    }

    return &*found;
}

const Subject* Journal::findSubject(int id) const {
    const std::vector<Subject>::const_iterator found =
        std::find_if(subjects_.begin(), subjects_.end(),
                     [id](const Subject& subject) {
                         return subject.getId() == id;
                     });

    if (found == subjects_.end()) {
        return nullptr;
    }

    return &*found;
}

const std::vector<Student>& Journal::getStudents() const {
    return students_;
}

const std::vector<Subject>& Journal::getSubjects() const {
    return subjects_;
}

const std::vector<Grade>& Journal::getGrades() const {
    return grades_;
}