#ifndef JOURNAL_H
#define JOURNAL_H

#include <cstddef>
#include <vector>

#include "grade.h"
#include "student.h"
#include "subject.h"

class Journal {
public:
    void addStudent(const Student& student);
    void addSubject(const Subject& subject);
    void addGrade(const Grade& grade);
    void removeGrade(std::size_t index);

    const Student* findStudent(int id) const;
    const Subject* findSubject(int id) const;

    const std::vector<Student>& getStudents() const;
    const std::vector<Subject>& getSubjects() const;
    const std::vector<Grade>& getGrades() const;

private:
    std::vector<Student> students_;
    std::vector<Subject> subjects_;
    std::vector<Grade> grades_;
};

#endif