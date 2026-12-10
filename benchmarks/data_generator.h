#pragma once

#include <filesystem>
#include <string>
#include <cstddef>
#include <stdexcept>
#include "filesystem/virtual_filesystem.h"

inline void GenerateData(
    VirtualFileSystem& fs,
    const std::filesystem::path& source,
    std::size_t count,
    bool repeat_names = false
) {
    if (!std::filesystem::is_regular_file(source)) {
        throw std::invalid_argument("Исходный файл не существует");
    }

    std::string source_name = source.filename().u8string();

    if (source_name.find("file_") == 0) {
        throw std::invalid_argument("Имя исходного файла не должно начинаться с file_");
    }

    const std::size_t files_per_folder = 100;

    fs.CreateFolder("/", "Benchmark");

    std::string folder_path;

    for (std::size_t i = 0; i < count; ++i) {
        if (i % files_per_folder == 0) {
            std::string folder_name =
                "folder_" + std::to_string(i / files_per_folder);

            fs.CreateFolder("/Benchmark", folder_name);

            folder_path = "/Benchmark/" + folder_name;
        }

        std::size_t number =
            repeat_names ? i % files_per_folder : i;

        std::string file_name =
            "file_" + std::to_string(number) + ".txt";

        fs.AttachFile(folder_path, source);
        fs.Rename(folder_path, source_name, file_name);
    }
}