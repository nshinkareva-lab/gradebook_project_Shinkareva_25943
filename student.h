#ifndef STUDENT_H
#define STUDENT_H

#include <string>

/// A student in the journal.
class Student {
public:
    /// Creates a student with an ID, a name and a group.
    Student(int id, const std::string& name, const std::string& group);

    /// Returns the student ID.
    int getId() const;

    /// Returns the student's name.
    const std::string& getName() const;

    /// Returns the student's group.
    const std::string& getGroup() const;

private:
    int id_;
    std::string name_;
    std::string group_;
};

#endif