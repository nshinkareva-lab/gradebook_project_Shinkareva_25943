#ifndef REPORT_FACTORY_H
#define REPORT_FACTORY_H

#include <memory>

#include "report.h"

class ReportFactory {
public:
    virtual ~ReportFactory() = default;

    std::vector<ReportRow> build(const Journal& journal) const;

protected:
    virtual std::unique_ptr<Report> createReport() const = 0;
};

class StudentReportFactory : public ReportFactory {
protected:
    std::unique_ptr<Report> createReport() const override;
};

class SubjectReportFactory : public ReportFactory {
protected:
    std::unique_ptr<Report> createReport() const override;
};

#endif