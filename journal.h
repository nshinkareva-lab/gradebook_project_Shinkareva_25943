#ifndef JOURNAL_H
#define JOURNAL_H

#include <cstddef>
#include <vector>

#include "grade.h"
#include "student.h"
#include "subject.h"

/// Stores students, subjects and grades.
class Journal {
public:
    /// Adds a student with a new positive ID.
    void addStudent(const Student& student);

    /// Adds a subject with a new positive ID.
    void addSubject(const Subject& subject);

    /// Adds a grade for an existing student and subject.
    void addGrade(const Grade& grade);

    /// Removes a grade by its zero-based index.
    void removeGrade(std::size_t index);

    /// Finds a student by ID, or returns nullptr.
    const Student* findStudent(int id) const;

    /// Finds a subject by ID, or returns nullptr.
    const Subject* findSubject(int id) const;

    /// Returns the list of students.
    const std::vector<Student>& getStudents() const;

    /// Returns the list of subjects.
    const std::vector<Subject>& getSubjects() const;

    /// Returns the list of grades.
    const std::vector<Grade>& getGrades() const;

private:
    std::vector<Student> students_;
    std::vector<Subject> subjects_;
    std::vector<Grade> grades_;
};

#endif