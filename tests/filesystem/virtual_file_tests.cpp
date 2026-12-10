#include "test_helpers.h"
#include "filesystem/virtual_file.h"

TEST_F(FileSystemTest, CreatesVirtualFile) {
    auto path = CreateFile("report.txt");
    VirtualFile file(path);

    EXPECT_EQ(file.GetName(), "report.txt");
    EXPECT_EQ(file.GetRealPath(), path);
    EXPECT_TRUE(file.IsAvailable());
}

TEST_F(FileSystemTest, RejectsMissingFile) {
    EXPECT_THROW(
        VirtualFile(temp_path_ / "missing.txt"),
        std::invalid_argument
    );
}

TEST_F(FileSystemTest, RejectsPhysicalDirectory) {
    EXPECT_THROW(
        VirtualFile{temp_path_},
        std::invalid_argument
    );
}

TEST_F(FileSystemTest, ReturnsActualFileSize) {
    auto path = CreateFile("report.txt", "12345");
    VirtualFile file(path);

    EXPECT_EQ(file.GetSize(), 5u);

    CreateFile("report.txt", "123456789");

    EXPECT_EQ(file.GetSize(), 9u);
}

TEST_F(FileSystemTest, RenamePreservesPhysicalFile) {
    auto path = CreateFile("report.txt");
    VirtualFile file(path);

    file.Rename("document.txt");

    EXPECT_EQ(file.GetName(), "document.txt");
    EXPECT_EQ(file.GetRealPath(), path);
    EXPECT_TRUE(std::filesystem::exists(path));

    EXPECT_FALSE(
        std::filesystem::exists(
            temp_path_ / "document.txt"
        )
    );
}

TEST_F(FileSystemTest, RejectsInvalidNames) {
    VirtualFile file(CreateFile("report.txt"));

    EXPECT_THROW(file.Rename(""), std::invalid_argument);
    EXPECT_THROW(file.Rename("."), std::invalid_argument);
    EXPECT_THROW(file.Rename(".."), std::invalid_argument);
    EXPECT_THROW(file.Rename("a/b"), std::invalid_argument);
    EXPECT_THROW(file.Rename("a\\b"), std::invalid_argument);

    EXPECT_EQ(file.GetName(), "report.txt");
}

TEST_F(FileSystemTest, DetectsUnavailableFile) {
    auto path = CreateFile("report.txt");
    VirtualFile file(path);

    std::filesystem::remove(path);

    EXPECT_FALSE(file.IsAvailable());
}