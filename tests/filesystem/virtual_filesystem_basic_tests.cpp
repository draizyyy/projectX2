#include "test_helpers.h"
#include "filesystem/virtual_filesystem.h"

TEST(VirtualFileSystemBasicTests, CreatesRoot) {
    VirtualFileSystem fs;

    ASSERT_NE(fs.GetRoot(), nullptr);
    EXPECT_EQ(fs.GetRoot()->GetName(), "/");
    EXPECT_TRUE(fs.GetRoot()->IsEmpty());
    EXPECT_EQ(fs.GetDirectory("/"), fs.GetRoot());
}

TEST(VirtualFileSystemBasicTests, CreatesFolder) {
    VirtualFileSystem fs;

    fs.CreateFolder("/", "Documents");

    auto directory = fs.GetDirectory("/Documents");

    EXPECT_EQ(directory->GetName(), "Documents");
    EXPECT_TRUE(directory->IsEmpty());
    EXPECT_EQ(fs.GetRoot()->GetCount(), 1u);
}

TEST(VirtualFileSystemBasicTests, CreatesNestedFolders) {
    VirtualFileSystem fs;

    fs.CreateFolder("/", "Documents");
    fs.CreateFolder("/Documents", "University");
    fs.CreateFolder("/Documents/University", "Math");

    auto directory = fs.GetDirectory(
        "/Documents/University/Math"
    );

    EXPECT_EQ(directory->GetName(), "Math");
    EXPECT_TRUE(directory->IsEmpty());
}

TEST(VirtualFileSystemBasicTests, RejectsInvalidPaths) {
    VirtualFileSystem fs;

    EXPECT_THROW(
        fs.GetDirectory(""),
        std::invalid_argument
    );

    EXPECT_THROW(
        fs.GetDirectory("Documents"),
        std::invalid_argument
    );

    EXPECT_THROW(
        fs.GetDirectory("/Missing"),
        std::invalid_argument
    );
}

TEST(VirtualFileSystemBasicTests, RejectsDuplicateFolder) {
    VirtualFileSystem fs;

    fs.CreateFolder("/", "Documents");

    EXPECT_THROW(
        fs.CreateFolder("/", "Documents"),
        std::invalid_argument
    );

    EXPECT_EQ(fs.GetRoot()->GetCount(), 1u);
}

TEST(VirtualFileSystemBasicTests, RejectsInvalidFolderNames) {
    VirtualFileSystem fs;

    EXPECT_THROW(
        fs.CreateFolder("/", ""),
        std::invalid_argument
    );

    EXPECT_THROW(
        fs.CreateFolder("/", ".."),
        std::invalid_argument
    );

    EXPECT_THROW(
        fs.CreateFolder("/", "a/b"),
        std::invalid_argument
    );

    EXPECT_TRUE(fs.GetRoot()->IsEmpty());
}

TEST_F(FileSystemTest, AttachesPhysicalFile) {
    VirtualFileSystem fs;

    auto path = CreateFile("report.txt");

    fs.CreateFolder("/", "Documents");
    fs.AttachFile("/Documents", path);

    auto entry = fs.GetDirectory("/Documents")
        ->Find("report.txt");

    ASSERT_TRUE(entry.has_value());
    ASSERT_NE(entry->file, nullptr);

    EXPECT_EQ(entry->file->GetRealPath(), path);
    EXPECT_EQ(entry->file->GetSize(), 5u);
    EXPECT_EQ(entry->directory, nullptr);
}

TEST_F(FileSystemTest, RejectsMissingPhysicalFile) {
    VirtualFileSystem fs;

    EXPECT_THROW(
        fs.AttachFile("/", temp_path_ / "missing.txt"),
        std::invalid_argument
    );

    EXPECT_TRUE(fs.GetRoot()->IsEmpty());
}

TEST_F(FileSystemTest, AllowsSameNameInDifferentFolders) {
    VirtualFileSystem fs;

    auto path = CreateFile("report.txt");

    fs.CreateFolder("/", "Documents");
    fs.CreateFolder("/", "Projects");

    fs.AttachFile("/Documents", path);
    fs.AttachFile("/Projects", path);

    EXPECT_TRUE(
        fs.GetDirectory("/Documents")->Contains("report.txt")
    );

    EXPECT_TRUE(
        fs.GetDirectory("/Projects")->Contains("report.txt")
    );
}

TEST_F(FileSystemTest, CannotNavigateIntoFile) {
    VirtualFileSystem fs;

    fs.AttachFile("/", CreateFile("report.txt"));

    EXPECT_THROW(
        fs.GetDirectory("/report.txt"),
        std::invalid_argument
    );
}