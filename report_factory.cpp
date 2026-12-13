#include "report_factory.h"

std::vector<ReportRow> ReportFactory::build(const Journal& journal) const {
    std::unique_ptr<Report> report = createReport();
    return report->build(journal);
}

std::unique_ptr<Report> StudentReportFactory::createReport() const {
    return std::make_unique<StudentReport>();
}

std::unique_ptr<Report> SubjectReportFactory::createReport() const {
    return std::make_unique<SubjectReport>();
}