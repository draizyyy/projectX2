#pragma once
#include "dictionary/tree_dict.h"
#include "path_collection.h"
#include <string>
#include <memory>

class FileIndex {
private:
    using Paths = std::shared_ptr<PathCollection>;
    std::unique_ptr<IDict<std::string, Paths>> index_ = MakeDict<std::string, Paths>();
//make dict должен не зависеть от treedict
public:
    void Add(const std::string& name, const AbsPath& path) {
        auto entry = index_->Find(name);
        if (entry) {
            (*entry)->Insert(path);
        } else {
            auto paths = std::make_shared<PathCollection>();
            paths->Insert(path);
            index_->Insert(name, paths);
        }
    }

    bool Remove(const std::string& name, const AbsPath& path) {
        auto entry = index_->Find(name);
        if (!entry || !(*entry)->Remove(path)) return false;
        if ((*entry)->empty()) index_->Remove(name);
        return true;
    }

    std::shared_ptr<const PathCollection> Find(const std::string& name) const {
        auto entry = index_->Find(name);
        return entry ? *entry : nullptr;
    }

    void Clear() { index_->Clear(); }
    std::size_t GetCount() const { return index_->size(); }
    bool IsEmpty() const { return index_->empty(); }
};
