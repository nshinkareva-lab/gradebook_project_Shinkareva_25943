#include "subject.h"

Subject::Subject(int id, const std::string& name)
    : id_(id), name_(name) {
}

int Subject::getId() const {
    return id_;
}

const std::string& Subject::getName() const {
    return name_;
}