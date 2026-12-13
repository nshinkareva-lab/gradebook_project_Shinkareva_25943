#ifndef GRADE_H
#define GRADE_H

class Grade {
public:
    Grade(int studentId, int subjectId, int value);

    int getStudentId() const;
    int getSubjectId() const;
    int getValue() const;

private:
    int studentId_;
    int subjectId_;
    int value_;
};

#endif