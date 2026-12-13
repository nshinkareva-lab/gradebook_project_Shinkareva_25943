#ifndef REPORT_FACTORY_H
#define REPORT_FACTORY_H

#include <memory>

#include "report.h"

/// Base class for factories that create reports.
class ReportFactory {
public:
    /// Destroys the factory.
    virtual ~ReportFactory() = default;

    /// Creates a report and builds its rows.
    std::vector<ReportRow> build(const Journal& journal) const;

protected:
    /// Creates the type of report provided by the factory.
    virtual std::unique_ptr<Report> createReport() const = 0;
};

/// Creates a report grouped by student.
class StudentReportFactory : public ReportFactory {
protected:
    std::unique_ptr<Report> createReport() const override;
};

/// Creates a report grouped by subject.
class SubjectReportFactory : public ReportFactory {
protected:
    std::unique_ptr<Report> createReport() const override;
};

#endif