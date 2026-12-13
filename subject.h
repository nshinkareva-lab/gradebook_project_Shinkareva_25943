#ifndef SUBJECT_H
#define SUBJECT_H

#include <string>

/// A subject in the journal.
class Subject {
public:
    /// Creates a subject with an ID and a name.
    Subject(int id, const std::string& name);

    /// Returns the subject ID.
    int getId() const;

    /// Returns the subject name.
    const std::string& getName() const;

private:
    int id_;
    std::string name_;
};

#endif