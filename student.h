#ifndef STUDENT_H
#define STUDENT_H

#include <string>

class Student {
public:
    Student(int id, const std::string& name, const std::string& group);

    int getId() const;
    const std::string& getName() const;
    const std::string& getGroup() const;

private:
    int id_;
    std::string name_;
    std::string group_;
};

#endif