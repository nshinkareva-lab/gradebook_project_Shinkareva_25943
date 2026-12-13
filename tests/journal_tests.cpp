#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <random>
#include <stdexcept>

#include "journal.h"
#include "report_factory.h"
#include "storage.h"

namespace {

Journal sampleJournal() {
    Journal journal;
    journal.addStudent(Student(1, "Anna Ivanova", "25943"));
    journal.addStudent(Student(2, "Ivan Petrov", "25943"));
    journal.addSubject(Subject(1, "OOP"));
    return journal;
}

TEST(GradeTest, ChecksValueAndDate) {
    EXPECT_THROW(Grade(1, 1, 1), std::invalid_argument);
    EXPECT_THROW(Grade(1, 1, 6), std::invalid_argument);
    EXPECT_THROW(Grade(1, 1, 5, "2025-02-29"), std::invalid_argument);
    EXPECT_EQ(Grade(1, 1, 5, "2024-02-29").getDate(), "2024-02-29");
}

TEST(GradeTest, AcceptsBothGradeBoundaries) {
    EXPECT_EQ(Grade(1, 1, 2).getValue(), 2);
    EXPECT_EQ(Grade(1, 1, 5).getValue(), 5);
}

TEST(GradeTest, RejectsInvalidCalendarDates) {
    EXPECT_THROW(Grade(1, 1, 5, "2026-04-31"), std::invalid_argument);
    EXPECT_THROW(Grade(1, 1, 5, "2026-13-01"), std::invalid_argument);
    EXPECT_THROW(Grade(1, 1, 5, "2026/12/13"), std::invalid_argument);
}

TEST(JournalTest, AddsGradeForExistingRecords) {
    Journal journal = sampleJournal();
    journal.addGrade(Grade(1, 1, 5));

    ASSERT_EQ(journal.getGrades().size(), 1U);
    EXPECT_EQ(journal.getGrades().front().getValue(), 5);
}

TEST(JournalTest, FindsStudentsById) {
    const Journal journal = sampleJournal();
    const Student* student = journal.findStudent(2);

    ASSERT_NE(student, nullptr);
    EXPECT_EQ(student->getName(), "Ivan Petrov");
    EXPECT_EQ(student->getGroup(), "25943");
    EXPECT_EQ(journal.findStudent(99), nullptr);
}

TEST(JournalTest, FindsSubjectsById) {
    Journal journal = sampleJournal();
    journal.addSubject(Subject(3, "Databases"));
    const Subject* subject = journal.findSubject(3);

    ASSERT_NE(subject, nullptr);
    EXPECT_EQ(subject->getName(), "Databases");
    EXPECT_EQ(journal.findSubject(2), nullptr);
}

TEST(JournalTest, RejectsNonPositiveIds) {
    Journal journal;

    EXPECT_THROW(journal.addStudent(Student(0, "Anna Ivanova", "25943")),
                 std::invalid_argument);
    EXPECT_THROW(journal.addSubject(Subject(-1, "Databases")),
                 std::invalid_argument);
    EXPECT_TRUE(journal.getStudents().empty());
    EXPECT_TRUE(journal.getSubjects().empty());
}

TEST(JournalTest, RejectsRemovalFromEmptyJournal) {
    Journal journal;

    EXPECT_THROW(journal.removeGrade(0), std::out_of_range);
}

TEST(JournalTest, RejectsMissingRecordsAndDuplicateIds) {
    Journal journal = sampleJournal();

    EXPECT_THROW(journal.addGrade(Grade(99, 1, 4)), std::invalid_argument);
    EXPECT_THROW(journal.addGrade(Grade(1, 99, 4)), std::invalid_argument);
    EXPECT_THROW(journal.addStudent(Student(1, "Other student", "25943")),
                 std::invalid_argument);
    EXPECT_THROW(journal.addSubject(Subject(1, "Other subject")),
                 std::invalid_argument);
    EXPECT_TRUE(journal.getGrades().empty());
}

TEST(JournalTest, RemovesOnlyTheSelectedGrade) {
    Journal journal = sampleJournal();
    journal.addGrade(Grade(1, 1, 2));
    journal.addGrade(Grade(1, 1, 4));
    journal.addGrade(Grade(1, 1, 5));

    journal.removeGrade(1);

    ASSERT_EQ(journal.getGrades().size(), 2U);
    EXPECT_EQ(journal.getGrades()[0].getValue(), 2);
    EXPECT_EQ(journal.getGrades()[1].getValue(), 5);
    EXPECT_THROW(journal.removeGrade(2), std::out_of_range);
}

TEST(ReportTest, ShowsAverageAndStudentWithoutGrades) {
    Journal journal = sampleJournal();
    journal.addGrade(Grade(1, 1, 5));
    journal.addGrade(Grade(1, 1, 4));

    const StudentReportFactory factory;
    const std::vector<ReportRow> rows = factory.build(journal);

    ASSERT_EQ(rows.size(), 2U);
    EXPECT_EQ(rows[0].gradeCount, 2U);
    ASSERT_TRUE(rows[0].average.has_value());
    EXPECT_DOUBLE_EQ(*rows[0].average, 4.5);
    EXPECT_EQ(rows[1].gradeCount, 0U);
    EXPECT_FALSE(rows[1].average.has_value());
}

TEST(ReportTest, UpdatesSubjectAverageAfterDeletion) {
    Journal journal = sampleJournal();
    journal.addGrade(Grade(1, 1, 2));
    journal.addGrade(Grade(2, 1, 5));
    journal.removeGrade(0);

    const SubjectReportFactory factory;
    const std::vector<ReportRow> rows = factory.build(journal);

    ASSERT_EQ(rows.size(), 1U);
    EXPECT_EQ(rows[0].name, "OOP");
    EXPECT_EQ(rows[0].gradeCount, 1U);
    ASSERT_TRUE(rows[0].average.has_value());
    EXPECT_DOUBLE_EQ(*rows[0].average, 5.0);
}

TEST(ReportTest, CalculatesEachStudentsAverageSeparately) {
    Journal journal = sampleJournal();
    journal.addGrade(Grade(1, 1, 3));
    journal.addGrade(Grade(2, 1, 5));

    const std::vector<ReportRow> rows = StudentReportFactory().build(journal);

    ASSERT_EQ(rows.size(), 2U);
    EXPECT_EQ(rows[0].gradeCount, 1U);
    EXPECT_EQ(rows[0].average, 3.0);
    EXPECT_EQ(rows[1].gradeCount, 1U);
    EXPECT_EQ(rows[1].average, 5.0);
}

TEST(ReportTest, KeepsSubjectsWithoutGrades) {
    Journal journal = sampleJournal();
    journal.addSubject(Subject(2, "Databases"));
    journal.addGrade(Grade(1, 1, 5));

    const std::vector<ReportRow> rows = SubjectReportFactory().build(journal);

    ASSERT_EQ(rows.size(), 2U);
    EXPECT_EQ(rows[1].name, "Databases");
    EXPECT_EQ(rows[1].gradeCount, 0U);
    EXPECT_FALSE(rows[1].average.has_value());
}

class StorageTest : public testing::Test {
protected:
    const std::filesystem::path path = std::filesystem::temp_directory_path() /
        ("gradebook-test-" + std::to_string(std::random_device{}()) + ".txt");

    void TearDown() override {
        std::error_code error;
        std::filesystem::remove(path, error);
    }
};

TEST_F(StorageTest, LoadsEmptyJournalWhenFileIsMissing) {
    const Journal journal = FileJournalStorage(path).load();

    EXPECT_TRUE(journal.getStudents().empty());
    EXPECT_TRUE(journal.getSubjects().empty());
    EXPECT_TRUE(journal.getGrades().empty());
}

TEST_F(StorageTest, RejectsUnknownFileVersion) {
    {
        std::ofstream file(path);
        file << "GRADEBOOK 99\n";
        ASSERT_TRUE(file);
    }

    EXPECT_THROW(FileJournalStorage(path).load(), std::runtime_error);
}

TEST_F(StorageTest, RejectsIncompleteGradeRecord) {
    {
        std::ofstream file(path);
        file << "GRADEBOOK 2\nS 1 \"Anna Ivanova\" \"25943\"\n"
             << "D 1 \"OOP\"\nG 1 1\n";
        ASSERT_TRUE(file);
    }

    EXPECT_THROW(FileJournalStorage(path).load(), std::runtime_error);
}

TEST_F(StorageTest, PreservesQuotesInNamesAfterReload) {
    Journal journal;
    journal.addStudent(Student(1, "Anna \"Anya\" Ivanova", "25943"));
    journal.addSubject(Subject(1, "Introduction to \"C++\""));

    const FileJournalStorage storage(path);
    storage.save(journal);

    const Journal loaded = storage.load();

    ASSERT_EQ(loaded.getStudents().size(), 1U);
    ASSERT_EQ(loaded.getSubjects().size(), 1U);
    EXPECT_EQ(loaded.getStudents()[0].getName(), "Anna \"Anya\" Ivanova");
    EXPECT_EQ(loaded.getSubjects()[0].getName(), "Introduction to \"C++\"");
}

TEST_F(StorageTest, SavesDateAndKeepsDeletionAfterReload) {
    Journal journal = sampleJournal();
    journal.addGrade(Grade(1, 1, 3, "2026-12-12"));
    journal.addGrade(Grade(1, 1, 5, "2026-12-13"));

    const FileJournalStorage storage(path);
    storage.save(journal);

    journal.removeGrade(0);
    storage.save(journal);

    const Journal loaded = storage.load();

    ASSERT_EQ(loaded.getStudents().size(), 2U);
    EXPECT_EQ(loaded.getStudents()[0].getName(), "Anna Ivanova");
    ASSERT_EQ(loaded.getSubjects().size(), 1U);
    ASSERT_EQ(loaded.getGrades().size(), 1U);
    EXPECT_EQ(loaded.getGrades()[0].getValue(), 5);
    EXPECT_EQ(loaded.getGrades()[0].getDate(), "2026-12-13");
}

TEST_F(StorageTest, LoadsOldGradeWithoutDate) {
    {
        std::ofstream file(path);
        file << "GRADEBOOK 1\nS 1 \"Anna Ivanova\" \"25943\"\n"
             << "D 1 \"OOP\"\nG 1 1 4\n";
    }

    const FileJournalStorage storage(path);
    const Journal journal = storage.load();

    ASSERT_EQ(journal.getGrades().size(), 1U);
    EXPECT_EQ(journal.getGrades()[0].getValue(), 4);
    EXPECT_TRUE(journal.getGrades()[0].getDate().empty());
}

}