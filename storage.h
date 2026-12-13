#ifndef STORAGE_H
#define STORAGE_H

#include <filesystem>

#include "journal.h"

/// Interface for loading and saving a journal.
class JournalStorage {
public:
    /// Destroys the storage object.
    virtual ~JournalStorage() = default;

    /// Loads the saved journal.
    virtual Journal load() const = 0;

    /// Saves the journal.
    virtual void save(const Journal& journal) const = 0;
};

/// Stores the journal in a local text file.
class FileJournalStorage : public JournalStorage {
public:
    /// Sets the path to the journal file.
    explicit FileJournalStorage(const std::filesystem::path& path);

    Journal load() const override;
    void save(const Journal& journal) const override;

private:
    std::filesystem::path path_;
};

#endif