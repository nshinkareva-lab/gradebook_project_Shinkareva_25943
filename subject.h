#ifndef SUBJECT_H
#define SUBJECT_H

#include <string>

class Subject {
public:
    Subject(int id, const std::string& name);

    int getId() const;
    const std::string& getName() const;

private:
    int id_;
    std::string name_;
};

#endif