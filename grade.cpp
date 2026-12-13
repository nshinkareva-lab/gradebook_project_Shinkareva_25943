#include "grade.h"

#include <stdexcept>

Grade::Grade(int studentId, int subjectId, int value)
    : studentId_(studentId), subjectId_(subjectId), value_(value) {
    if (value_ < 2 || value_ > 5) {
        throw std::invalid_argument("Grade must be between 2 and 5");
    }
}

int Grade::getStudentId() const {
    return studentId_;
}

int Grade::getSubjectId() const {
    return subjectId_;
}

int Grade::getValue() const {
    return value_;
}