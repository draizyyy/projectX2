#pragma once

#include "directory_entry.h"
#include "virtual_file.h"
#include "tree_lib/ternary_tree.h"

#include <optional>
#include <stdexcept>
#include <utility>

class Directory {
private:
    std::string name_;
    TernaryTree<DirectoryEntry> children_;

public:
    Directory(std::string name) : name_(std::move(name)) {}

    const std::string& GetName() const {
        return name_;
    }

    void Rename(std::string name) {
        if (name.empty() || name == "." || name == ".." ||
            name.find_first_of("/\\") != std::string::npos) {
            throw std::invalid_argument("Недопустимое имя папки");
        }

        name_ = std::move(name);
    }

    bool Contains(const std::string& name) const {
        return children_.Contains({name, nullptr, nullptr});
    }

    std::optional<DirectoryEntry> Find(const std::string& name) const {
        return children_.Find({name, nullptr, nullptr});
    }

    void AddFile(std::shared_ptr<VirtualFile> file) {
        if (!file) {
            throw std::invalid_argument("Пустой указатель на файл");
        }

        if (Contains(file->GetName())) {
            throw std::invalid_argument("Имя уже занято");
        }

        children_.Insert({file->GetName(), file, nullptr});
    }

    void AddDirectory(std::shared_ptr<Directory> directory) {
        if (!directory) {
            throw std::invalid_argument("Пустой указатель на папку");
        }

        if (Contains(directory->GetName())) {
            throw std::invalid_argument("Имя уже занято");
        }

        children_.Insert({directory->GetName(), nullptr, directory});
    }

    bool Remove(const std::string& name) {
        return children_.Remove({name, nullptr, nullptr});
    }

    template <typename Func>
    void ForEach(Func&& func) const {
        children_.ForEach(std::forward<Func>(func));
    }

    std::size_t GetCount() const {
        return children_.size();
    }

    bool IsEmpty() const {
        return children_.empty();
    }
};