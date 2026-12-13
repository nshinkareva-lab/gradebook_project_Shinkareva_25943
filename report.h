#ifndef REPORT_H
#define REPORT_H

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "journal.h"

/// One row of a report.
struct ReportRow {
    /// Name shown in the report.
    std::string name;

    /// Number of grades in this row.
    std::size_t gradeCount;

    /// Average grade, if this row has any grades.
    std::optional<double> average;
};

/// Base class for grade reports.
class Report {
public:
    /// Destroys the report.
    virtual ~Report() = default;

    /// Builds a list of report rows.
    virtual std::vector<ReportRow> build(const Journal& journal) const = 0;
};

/// Groups grades by student.
class StudentReport : public Report {
public:
    std::vector<ReportRow> build(const Journal& journal) const override;
};

/// Groups grades by subject.
class SubjectReport : public Report {
public:
    std::vector<ReportRow> build(const Journal& journal) const override;
};

#endif