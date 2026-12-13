#include "report.h"

namespace {

template <typename Matches>
ReportRow makeRow(const std::string& name, const std::vector<Grade>& grades,
                  Matches matches) {
    ReportRow row{name, 0, std::nullopt};
    double sum = 0.0;

    for (const Grade& grade : grades) {
        if (matches(grade)) {
            sum += grade.getValue();
            ++row.gradeCount;
        }
    }

    if (row.gradeCount > 0) {
        row.average = sum / row.gradeCount;
    }

    return row;
}

}

std::vector<ReportRow> StudentReport::build(const Journal& journal) const {
    std::vector<ReportRow> rows;

    for (const Student& student : journal.getStudents()) {
        rows.push_back(makeRow(student.getName(), journal.getGrades(),
            [&student](const Grade& grade) {
                return grade.getStudentId() == student.getId();
            }));
    }

    return rows;
}

std::vector<ReportRow> SubjectReport::build(const Journal& journal) const {
    std::vector<ReportRow> rows;

    for (const Subject& subject : journal.getSubjects()) {
        rows.push_back(makeRow(subject.getName(), journal.getGrades(),
            [&subject](const Grade& grade) {
                return grade.getSubjectId() == subject.getId();
            }));
    }

    return rows;
}