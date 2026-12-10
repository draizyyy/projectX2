#include "test_helpers.h"
#include "filesystem/virtual_filesystem.h"

TEST_F(FileSystemTest, RenameVirtualFile) {
    VirtualFileSystem fs;

    auto path = CreateFile("report.txt");

    fs.AttachFile("/", path);
    fs.Rename("/", "report.txt", "document.txt");

    EXPECT_FALSE(fs.GetRoot()->Contains("report.txt"));

    auto entry = fs.GetRoot()->Find("document.txt");

    ASSERT_TRUE(entry.has_value());
    ASSERT_NE(entry->file, nullptr);

    EXPECT_EQ(entry->file->GetName(), "document.txt");
    EXPECT_EQ(entry->file->GetRealPath(), path);
    EXPECT_TRUE(std::filesystem::exists(path));
    EXPECT_EQ(fs.GetRoot()->GetCount(), 1u);
}

TEST(VirtualFileSystemOperationsTests, RenameFolder) {
    VirtualFileSystem fs;

    fs.CreateFolder("/", "Documents");
    fs.CreateFolder("/Documents", "Math");

    fs.Rename("/", "Documents", "University");

    EXPECT_FALSE(fs.GetRoot()->Contains("Documents"));
    EXPECT_TRUE(fs.GetRoot()->Contains("University"));

    EXPECT_EQ(
        fs.GetDirectory("/University/Math")->GetName(),
        "Math"
    );
}

TEST(VirtualFileSystemOperationsTests, RejectRenameCollision) {
    VirtualFileSystem fs;

    fs.CreateFolder("/", "Documents");
    fs.CreateFolder("/", "Projects");

    EXPECT_THROW(
        fs.Rename("/", "Documents", "Projects"),
        std::invalid_argument
    );

    EXPECT_TRUE(fs.GetRoot()->Contains("Documents"));
    EXPECT_TRUE(fs.GetRoot()->Contains("Projects"));
    EXPECT_EQ(fs.GetRoot()->GetCount(), 2u);
}

TEST(VirtualFileSystemOperationsTests, RejectRenameMissingEntry) {
    VirtualFileSystem fs;

    EXPECT_THROW(
        fs.Rename("/", "Missing", "New"),
        std::invalid_argument
    );
}

TEST(VirtualFileSystemOperationsTests, RejectInvalidRename) {
    VirtualFileSystem fs;

    fs.CreateFolder("/", "Documents");

    EXPECT_THROW(
        fs.Rename("/", "Documents", ""),
        std::invalid_argument
    );

    EXPECT_TRUE(fs.GetRoot()->Contains("Documents"));

    EXPECT_EQ(
        fs.GetDirectory("/Documents")->GetName(),
        "Documents"
    );
}

TEST_F(FileSystemTest, MoveVirtualFile) {
    VirtualFileSystem fs;

    auto path = CreateFile("report.txt");

    fs.CreateFolder("/", "Documents");
    fs.CreateFolder("/", "Projects");
    fs.AttachFile("/Documents", path);

    auto original = fs.GetDirectory("/Documents")
        ->Find("report.txt");

    ASSERT_TRUE(original.has_value());

    fs.Move("/Documents", "report.txt", "/Projects");

    EXPECT_FALSE(
        fs.GetDirectory("/Documents")->Contains("report.txt")
    );

    auto moved = fs.GetDirectory("/Projects")
        ->Find("report.txt");

    ASSERT_TRUE(moved.has_value());
    ASSERT_NE(moved->file, nullptr);

    EXPECT_EQ(moved->file, original->file);
    EXPECT_EQ(moved->file->GetRealPath(), path);
    EXPECT_TRUE(std::filesystem::exists(path));
}

TEST_F(FileSystemTest, MoveFolderWithContent) {
    VirtualFileSystem fs;

    auto path = CreateFile("report.txt");

    fs.CreateFolder("/", "Documents");
    fs.CreateFolder("/", "Projects");
    fs.CreateFolder("/Documents", "Math");
    fs.AttachFile("/Documents/Math", path);

    auto original = fs.GetDirectory("/Documents/Math");

    fs.Move("/Documents", "Math", "/Projects");

    EXPECT_FALSE(
        fs.GetDirectory("/Documents")->Contains("Math")
    );

    auto moved = fs.GetDirectory("/Projects/Math");

    EXPECT_EQ(original, moved);
    EXPECT_TRUE(moved->Contains("report.txt"));
    EXPECT_TRUE(std::filesystem::exists(path));
}

TEST(VirtualFileSystemOperationsTests, RejectMoveCollision) {
    VirtualFileSystem fs;

    fs.CreateFolder("/", "Documents");
    fs.CreateFolder("/", "Projects");
    fs.CreateFolder("/Documents", "Math");
    fs.CreateFolder("/Projects", "Math");

    EXPECT_THROW(
        fs.Move("/Documents", "Math", "/Projects"),
        std::invalid_argument
    );

    EXPECT_TRUE(
        fs.GetDirectory("/Documents")->Contains("Math")
    );

    EXPECT_TRUE(
        fs.GetDirectory("/Projects")->Contains("Math")
    );
}

TEST(VirtualFileSystemOperationsTests, RejectMoveIntoItself) {
    VirtualFileSystem fs;

    fs.CreateFolder("/", "Documents");

    EXPECT_THROW(
        fs.Move("/", "Documents", "/Documents"),
        std::invalid_argument
    );

    EXPECT_TRUE(fs.GetRoot()->Contains("Documents"));
}

TEST(VirtualFileSystemOperationsTests, RejectMoveIntoDescendant) {
    VirtualFileSystem fs;

    fs.CreateFolder("/", "Documents");
    fs.CreateFolder("/Documents", "University");
    fs.CreateFolder("/Documents/University", "Math");

    EXPECT_THROW(
        fs.Move(
            "/",
            "Documents",
            "/Documents/University/Math"
        ),
        std::invalid_argument
    );

    EXPECT_EQ(
        fs.GetDirectory("/Documents/University/Math")
            ->GetName(),
        "Math"
    );
}

TEST(VirtualFileSystemOperationsTests, MoveIntoSameFolder) {
    VirtualFileSystem fs;

    fs.CreateFolder("/", "Documents");

    EXPECT_NO_THROW(
        fs.Move("/", "Documents", "/")
    );

    EXPECT_EQ(fs.GetRoot()->GetCount(), 1u);
}

TEST(VirtualFileSystemOperationsTests, RejectMoveMissingEntry) {
    VirtualFileSystem fs;

    fs.CreateFolder("/", "Documents");

    EXPECT_THROW(
        fs.Move("/", "Missing", "/Documents"),
        std::invalid_argument
    );
}

TEST(VirtualFileSystemOperationsTests, RejectMoveToMissingFolder) {
    VirtualFileSystem fs;

    fs.CreateFolder("/", "Documents");

    EXPECT_THROW(
        fs.Move("/", "Documents", "/Missing"),
        std::invalid_argument
    );

    EXPECT_TRUE(fs.GetRoot()->Contains("Documents"));
}

TEST_F(FileSystemTest, RemoveVirtualFile) {
    VirtualFileSystem fs;

    auto path = CreateFile("report.txt");

    fs.AttachFile("/", path);
    fs.Remove("/", "report.txt");

    EXPECT_FALSE(fs.GetRoot()->Contains("report.txt"));
    EXPECT_TRUE(fs.GetRoot()->IsEmpty());
    EXPECT_TRUE(std::filesystem::exists(path));
    EXPECT_EQ(std::filesystem::file_size(path), 5u);
}

TEST_F(FileSystemTest, RemoveFolderWithContent) {
    VirtualFileSystem fs;

    auto path = CreateFile("report.txt");

    fs.CreateFolder("/", "Documents");
    fs.CreateFolder("/Documents", "Math");
    fs.AttachFile("/Documents/Math", path);

    fs.Remove("/", "Documents");

    EXPECT_TRUE(fs.GetRoot()->IsEmpty());
    EXPECT_TRUE(std::filesystem::exists(path));

    EXPECT_THROW(
        fs.GetDirectory("/Documents/Math"),
        std::invalid_argument
    );
}

TEST(VirtualFileSystemOperationsTests, RejectRemoveMissingEntry) {
    VirtualFileSystem fs;

    EXPECT_THROW(
        fs.Remove("/", "Missing"),
        std::invalid_argument
    );
}

TEST_F(FileSystemTest, OperationsPreservePhysicalContent) {
    VirtualFileSystem fs;

    auto path = CreateFile("report.txt", "Original content");

    fs.CreateFolder("/", "Documents");
    fs.AttachFile("/", path);

    fs.Rename("/", "report.txt", "new.txt");
    fs.Move("/", "new.txt", "/Documents");
    fs.Remove("/Documents", "new.txt");

    std::ifstream input(path, std::ios::binary);

    ASSERT_TRUE(input.is_open());

    std::string content;
    std::getline(input, content);

    EXPECT_EQ(content, "Original content");
}