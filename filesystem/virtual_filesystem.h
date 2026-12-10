#pragma once

#include "directory.h"
#include "dictionary/tree_dict.h"
#include "search/file_index.h"

#include <sstream>

class VirtualFileSystem {
private:
    std::shared_ptr<Directory> root_;
    FileIndex index_;
    bool index_dirty_ = true;

    void IndexDirectory(
        const Directory& directory,
        const std::string& path
    ) {
        directory.ForEach([&](const DirectoryEntry& entry) {
            std::string full_path = path + entry.name;

            if (entry.file) {
                index_.Add(entry.name, full_path);
            } else {
                IndexDirectory(*entry.directory, full_path + "/");
            }
        });
    }

    template <typename Func>
    void SearchDirectoryLinear(
        const Directory& directory,
        const std::string& path,
        const std::string& name,
        Func& func
    ) const {
        directory.ForEach([&](const DirectoryEntry& entry) {
            if (entry.file) {
                if (entry.name == name) {
                    func(path + entry.name);
                }
            } else {
                SearchDirectoryLinear(
                    *entry.directory,
                    path + entry.name + "/",
                    name,
                    func
                );
            }
        });
    }

public:
    VirtualFileSystem()
        : root_(std::make_shared<Directory>("/")) {}

    std::shared_ptr<Directory> GetRoot() const {
        return root_;
    }

    std::shared_ptr<Directory> GetDirectory(
        const std::string& path
    ) const {
        if (path.empty() || path.front() != '/') {
            throw std::invalid_argument("Недопустимый путь");
        }

        if (path == "/") {
            return root_;
        }

        auto current = root_;

        std::istringstream stream(path.substr(1));
        std::string name;

        while (std::getline(stream, name, '/')) {
            if (name.empty()) {
                throw std::invalid_argument("Недопустимый путь");
            }

            auto entry = current->Find(name);

            if (!entry || !entry->directory) {
                throw std::invalid_argument("Папка не найдена");
            }

            current = entry->directory;
        }

        return current;
    }

    void CreateFolder(const std::string& path, const std::string& name) {
        if (name.empty() || name == "." || name == ".." ||
            name.find_first_of("/\\") != std::string::npos) {
            throw std::invalid_argument("Недопустимое имя папки");
        }

        auto parent = GetDirectory(path);
        auto directory = std::make_shared<Directory>(name);

        parent->AddDirectory(directory);
    }

    void AttachFile(const std::string& path,
                const std::filesystem::path& real_path,
                std::optional<std::string> name = std::nullopt) {
        auto parent = GetDirectory(path);
        auto file = std::make_shared<VirtualFile>(real_path);

        if (name) {
            file->Rename(*name);
        }

        parent->AddFile(file);
        index_dirty_ = true;
    }

    void Remove(const std::string& path, const std::string& name) {
        auto parent = GetDirectory(path);

        if (!parent->Remove(name)) {
            throw std::invalid_argument("Элемент не найден");
        }
        index_dirty_ = true;
    }

    void Rename(const std::string& path, const std::string& old_name,
        const std::string& new_name) 
        {
        auto parent = GetDirectory(path);
        auto entry = parent->Find(old_name);

        if (!entry) {
            throw std::invalid_argument("Элемент не найден");
        }

        if (old_name == new_name) {
            return;
        }

        if (parent->Contains(new_name)) {
            throw std::invalid_argument("Имя уже занято");
        }

        if (entry->file) {
            entry->file->Rename(new_name);
            parent->AddFile(entry->file);
        } else {
            entry->directory->Rename(new_name);
            parent->AddDirectory(entry->directory);
        }

        parent->Remove(old_name);
        index_dirty_ = true;
    }
    void Move(const std::string& source_path, const std::string& name,
        const std::string& destination_path) 
        {
        auto source = GetDirectory(source_path);
        auto destination = GetDirectory(destination_path);

        auto entry = source->Find(name);

        if (!entry) {
            throw std::invalid_argument("Элемент не найден");
        }

        if (source == destination) {
            return;
        }

        if (destination->Contains(name)) {
            throw std::invalid_argument("Имя уже занято");
        }

        if (entry->directory) {
            std::string folder_path = source_path;

            if (folder_path.back() != '/') {
                folder_path += '/';
            }

            folder_path += name + "/";

            std::string target_path = destination_path;

            if (target_path.back() != '/') {
                target_path += '/';
            }

            if (target_path.compare(0, folder_path.size(), folder_path) == 0) {
                throw std::invalid_argument(
                    "Нельзя переместить папку внутрь себя или своих потомков"
                );
            }

            destination->AddDirectory(entry->directory);
        } else {
            destination->AddFile(entry->file);
        }

        source->Remove(name);
        index_dirty_ = true;
    }
    void BuildIndex() {
        index_dirty_ = true;
        index_.Clear();
        IndexDirectory(*root_, "/");
        index_dirty_ = false;
    }

    std::shared_ptr<const PathCollection> SearchIndexed(
        const std::string& name
    ) {
        if (index_dirty_) {
            BuildIndex();
        }

        return index_.Find(name);
    }

    template <typename Func>
    void SearchLinear(const std::string& name, Func&& func) const {
        SearchDirectoryLinear(*root_, "/", name, func);
    }
};
