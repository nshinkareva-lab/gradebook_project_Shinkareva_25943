#ifndef STORAGE_H
#define STORAGE_H

#include <filesystem>

#include "journal.h"

class JournalStorage {
public:
    virtual ~JournalStorage() = default;

    virtual Journal load() const = 0;
    virtual void save(const Journal& journal) const = 0;
};

class FileJournalStorage : public JournalStorage {
public:
    explicit FileJournalStorage(const std::filesystem::path& path);

    Journal load() const override;
    void save(const Journal& journal) const override;

private:
    std::filesystem::path path_;
};

#endif