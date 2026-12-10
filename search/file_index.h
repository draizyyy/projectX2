#pragma once

#include "index_entry.h"

class FileIndex {
private:
    TernaryTree<IndexEntry> index_;

public:
    void Add(
        const std::string& name,
        const std::string& path
    ) {
        auto entry = index_.Find({name, nullptr});

        if (entry) {
            entry->paths->Insert(path);
        } else {
            auto paths = std::make_shared<TernaryTree<std::string>>();

            paths->Insert(path);

            index_.Insert({name, paths});
        }
    }

    bool Remove(
        const std::string& name,
        const std::string& path
    ) {
        auto entry = index_.Find({name, nullptr});

        if (!entry) {
            return false;
        }

        if (!entry->paths->Remove(path)) {
            return false;
        }

        if (entry->paths->empty()) {
            index_.Remove({name, nullptr});
        }

        return true;
    }

    std::shared_ptr<const TernaryTree<std::string>> Find(
        const std::string& name
    ) const {
        auto entry = index_.Find({name, nullptr});

        if (!entry) {
            return nullptr;
        }

        return entry->paths;
    }

    void Clear() {
        index_ = TernaryTree<IndexEntry>();
    }

    std::size_t GetCount() const {
        return index_.size();
    }

    bool IsEmpty() const {
        return index_.empty();
    }
};