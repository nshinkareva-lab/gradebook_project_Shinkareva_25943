#ifndef REPORT_H
#define REPORT_H

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "journal.h"

struct ReportRow {
    std::string name;
    std::size_t gradeCount;
    std::optional<double> average;
};

class Report {
public:
    virtual ~Report() = default;
    virtual std::vector<ReportRow> build(const Journal& journal) const = 0;
};

class StudentReport : public Report {
public:
    std::vector<ReportRow> build(const Journal& journal) const override;
};

class SubjectReport : public Report {
public:
    std::vector<ReportRow> build(const Journal& journal) const override;
};

#endif