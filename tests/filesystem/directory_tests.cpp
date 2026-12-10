#include "test_helpers.h"
#include "filesystem/directory.h"

TEST(DirectoryTests, EmptyDirectory) {
    Directory directory("Documents");

    EXPECT_EQ(directory.GetName(), "Documents");
    EXPECT_EQ(directory.GetCount(), 0u);
    EXPECT_TRUE(directory.IsEmpty());
}

TEST_F(FileSystemTest, AddFile) {
    Directory directory("Documents");

    auto file = std::make_shared<VirtualFile>(
        CreateFile("report.txt")
    );

    directory.AddFile(file);

    EXPECT_TRUE(directory.Contains("report.txt"));
    EXPECT_EQ(directory.GetCount(), 1u);
    EXPECT_FALSE(directory.IsEmpty());

    auto entry = directory.Find("report.txt");

    ASSERT_TRUE(entry.has_value());
    EXPECT_EQ(entry->file, file);
    EXPECT_EQ(entry->directory, nullptr);
}

TEST(DirectoryTests, AddDirectory) {
    Directory parent("Documents");
    auto child = std::make_shared<Directory>("Math");

    parent.AddDirectory(child);

    auto entry = parent.Find("Math");

    ASSERT_TRUE(entry.has_value());
    EXPECT_EQ(entry->directory, child);
    EXPECT_EQ(entry->file, nullptr);
    EXPECT_EQ(parent.GetCount(), 1u);
}

TEST(DirectoryTests, RejectDuplicateDirectories) {
    Directory directory("Documents");

    directory.AddDirectory(
        std::make_shared<Directory>("Math")
    );

    EXPECT_THROW(
        directory.AddDirectory(
            std::make_shared<Directory>("Math")
        ),
        std::invalid_argument
    );

    EXPECT_EQ(directory.GetCount(), 1u);
}

TEST_F(FileSystemTest, RejectDuplicateFiles) {
    Directory directory("Documents");

    auto file = std::make_shared<VirtualFile>(
        CreateFile("report.txt")
    );

    directory.AddFile(file);

    EXPECT_THROW(
        directory.AddFile(file),
        std::invalid_argument
    );

    EXPECT_EQ(directory.GetCount(), 1u);
}

TEST_F(FileSystemTest, RejectFileAndDirectoryWithSameName) {
    Directory directory("Documents");

    auto file = std::make_shared<VirtualFile>(
        CreateFile("report.txt")
    );

    directory.AddFile(file);

    EXPECT_THROW(
        directory.AddDirectory(
            std::make_shared<Directory>("report.txt")
        ),
        std::invalid_argument
    );

    EXPECT_EQ(directory.GetCount(), 1u);
}

TEST(DirectoryTests, RejectNullPointers) {
    Directory directory("Documents");

    EXPECT_THROW(
        directory.AddFile(nullptr),
        std::invalid_argument
    );

    EXPECT_THROW(
        directory.AddDirectory(nullptr),
        std::invalid_argument
    );

    EXPECT_TRUE(directory.IsEmpty());
}

TEST(DirectoryTests, FindMissingEntry) {
    Directory directory("Documents");

    EXPECT_FALSE(directory.Contains("Math"));
    EXPECT_FALSE(directory.Find("Math").has_value());
}

TEST(DirectoryTests, RemoveEntry) {
    Directory directory("Documents");

    directory.AddDirectory(
        std::make_shared<Directory>("Math")
    );

    EXPECT_TRUE(directory.Remove("Math"));
    EXPECT_FALSE(directory.Contains("Math"));
    EXPECT_TRUE(directory.IsEmpty());
    EXPECT_FALSE(directory.Remove("Math"));
}

TEST(DirectoryTests, SortedTraversal) {
    Directory directory("Documents");

    directory.AddDirectory(
        std::make_shared<Directory>("Physics")
    );

    directory.AddDirectory(
        std::make_shared<Directory>("Math")
    );

    directory.AddDirectory(
        std::make_shared<Directory>("History")
    );

    std::string result;

    directory.ForEach([&](const DirectoryEntry& entry) {
        result += entry.name + " ";
    });

    EXPECT_EQ(result, "History Math Physics ");
}

TEST(DirectoryTests, RenameDirectory) {
    Directory directory("Documents");

    directory.Rename("Projects");

    EXPECT_EQ(directory.GetName(), "Projects");
}

TEST(DirectoryTests, RejectInvalidRename) {
    Directory directory("Documents");

    EXPECT_THROW(
        directory.Rename(""),
        std::invalid_argument
    );

    EXPECT_THROW(
        directory.Rename("a/b"),
        std::invalid_argument
    );

    EXPECT_EQ(directory.GetName(), "Documents");
}