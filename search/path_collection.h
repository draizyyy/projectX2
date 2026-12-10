#pragma once
#include "dictionary/tree_dict.h"
#include <string>

using AbsPath = std::string;

class PathCollection {
private:
    std::unique_ptr<IDict<AbsPath, bool>> paths_ = MakeDict<AbsPath, bool>();

public:
    void Insert(const AbsPath& path) { paths_->Insert(path, true); }
    bool Remove(const AbsPath& path) { return paths_->Remove(path); }
    bool Contains(const AbsPath& path) const { return paths_->Contains(path); }
    std::size_t size() const { return paths_->size(); }
    bool empty() const { return paths_->empty(); }

    template <typename Func>
    void ForEach(Func&& func) const {
        paths_->ForEach([&](const AbsPath& path, const bool&) { func(path); });
    }
};
