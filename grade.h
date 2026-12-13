#ifndef GRADE_H
#define GRADE_H

#include <string>

/// A grade given to a student in one subject.
class Grade {
public:
    /// Creates a grade from 2 to 5 with an optional date.
    Grade(int studentId, int subjectId, int value, const std::string& date = {});

    /// Returns the ID of the student.
    int getStudentId() const;

    /// Returns the ID of the subject.
    int getSubjectId() const;

    /// Returns the grade value.
    int getValue() const;

    /// Returns the date in YYYY-MM-DD format, or an empty string.
    const std::string& getDate() const;

private:
    int studentId_;
    int subjectId_;
    int value_;
    std::string date_;
};

#endif