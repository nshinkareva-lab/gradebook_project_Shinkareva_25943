#ifndef GRADE_H
#define GRADE_H

#include <string>

class Grade {
public:
    Grade(int studentId, int subjectId, int value, const std::string& date = {});

    int getStudentId() const;
    int getSubjectId() const;
    int getValue() const;
    const std::string& getDate() const;

private:
    int studentId_;
    int subjectId_;
    int value_;
    std::string date_;
};

#endif