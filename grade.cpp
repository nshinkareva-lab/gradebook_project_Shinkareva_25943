#include "grade.h"

#include <stdexcept>

namespace {

bool validDate(const std::string& date) {
    if (date.size() != 10 || date[4] != '-' || date[7] != '-') {
        return false;
    }

    const std::string digits = date.substr(0, 4) + date.substr(5, 2) + date.substr(8, 2);
    if (digits.find_first_not_of("0123456789") != std::string::npos) {
        return false;
    }

    const int year = std::stoi(date.substr(0, 4));
    const int month = std::stoi(date.substr(5, 2));
    const int day = std::stoi(date.substr(8, 2));

    if (year < 1 || month < 1 || month > 12 || day < 1) {
        return false;
    }

    const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    const bool leapYear = year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
    return day <= days[month - 1] + (month == 2 && leapYear ? 1 : 0);
}

}

Grade::Grade(int studentId, int subjectId, int value, const std::string& date)
    : studentId_(studentId), subjectId_(subjectId), value_(value), date_(date) {
    if (value_ < 2 || value_ > 5) {
        throw std::invalid_argument("Grade must be between 2 and 5");
    }

    if (!date_.empty() && !validDate(date_)) {
        throw std::invalid_argument("Grade date must be a valid YYYY-MM-DD date");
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

const std::string& Grade::getDate() const {
    return date_;
}