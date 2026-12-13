#include "student.h"

Student::Student(int id, const std::string& name, const std::string& group)
    : id_(id), name_(name), group_(group) {
}

int Student::getId() const {
    return id_;
}

const std::string& Student::getName() const {
    return name_;
}

const std::string& Student::getGroup() const {
    return group_;
}