#pragma once

#include <string>
#include <filesystem>
#include <stdexcept>
#include <utility>

class VirtualFile {
private:
    std::string name_;
    std::filesystem::path real_path_;

public:
    VirtualFile(const std::filesystem::path& path)
        : real_path_(std::filesystem::absolute(path)) {

        if (!std::filesystem::is_regular_file(real_path_)) {
            throw std::invalid_argument("Файл не существует");
        }

        name_ = real_path_.filename().u8string();
    }

    const std::string& GetName() const {
        return name_;
    }

    const std::filesystem::path& GetRealPath() const {
        return real_path_;
    }

    void Rename(std::string name) {
        if (name.empty() || name == "." || name == ".." ||
            name.find_first_of("/\\") != std::string::npos) {
            throw std::invalid_argument("Недопустимое имя файла");
        }

        name_ = std::move(name);
    }

    std::uintmax_t GetSize() const {
        return std::filesystem::file_size(real_path_);
    }

    bool IsAvailable() const {
        std::error_code error;
        return std::filesystem::is_regular_file(real_path_, error);
    }
};