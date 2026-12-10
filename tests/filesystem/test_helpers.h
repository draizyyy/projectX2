#pragma once

#include <gtest/gtest.h>
#include <filesystem>
#include <fstream>
#include <chrono>
#include <string>
#include <stdexcept>

class FileSystemTest : public testing::Test {
protected:
    std::filesystem::path temp_path_;

    void SetUp() override {
        auto base = std::filesystem::temp_directory_path();

        auto stamp = std::chrono::steady_clock::now()
            .time_since_epoch().count();

        for (int i = 0; i < 100; ++i) {
            auto path = base / (
                "virtualfs_test_" +
                std::to_string(stamp) + "_" +
                std::to_string(i)
            );

            if (std::filesystem::create_directory(path)) {
                temp_path_ = path;
                return;
            }
        }

        FAIL() << "Не удалось создать временную папку";
    }

    void TearDown() override {
        if (!temp_path_.empty()) {
            std::error_code error;
            std::filesystem::remove_all(temp_path_, error);

            EXPECT_FALSE(error)
                << "Не удалось удалить временную папку";
        }
    }

    std::filesystem::path CreateFile(
        const std::string& name,
        const std::string& content = "12345"
    ) {
        auto path = temp_path_ / name;

        std::ofstream output(path, std::ios::binary);
        output << content;
        output.close();

        if (!output) {
            throw std::runtime_error(
                "Не удалось создать тестовый файл"
            );
        }

        return path;
    }
};