#include "../filesystem/test_helpers.h"
#include "filesystem/virtual_filesystem.h"

class SearchTests : public FileSystemTest {
protected:
    VirtualFileSystem fs_;

    void CompareResults(
        const std::string& name,
        std::size_t expected_count
    ) {
        auto indexed = fs_.SearchIndexed(name);

        std::size_t count = 0;

        fs_.SearchLinear(name, [&](const std::string& path) {
            ++count;

            EXPECT_NE(indexed, nullptr);

            if (indexed) {
                EXPECT_TRUE(indexed->Contains(path));
            }
        });

        EXPECT_EQ(count, expected_count);

        if (expected_count == 0) {
            EXPECT_EQ(indexed, nullptr);
        } else {
            ASSERT_NE(indexed, nullptr);
            EXPECT_EQ(indexed->size(), expected_count);
        }
    }
};

TEST_F(SearchTests, EmptyFileSystem) {
    CompareResults("main.cpp", 0);
}

TEST_F(SearchTests, FindSingleFile) {
    fs_.AttachFile("/", CreateFile("main.cpp"));

    CompareResults("main.cpp", 1);

    auto paths = fs_.SearchIndexed("main.cpp");

    ASSERT_NE(paths, nullptr);

    EXPECT_TRUE(paths->Contains("/main.cpp"));
}

TEST_F(SearchTests, FindMissingFile) {
    fs_.AttachFile("/", CreateFile("main.cpp"));

    CompareResults("missing.txt", 0);
}

TEST_F(SearchTests, FindFilesWithSameName) {
    auto path = CreateFile("main.cpp");

    fs_.CreateFolder("/", "Projects");
    fs_.CreateFolder("/", "Documents");

    fs_.AttachFile("/", path);
    fs_.AttachFile("/Projects", path);
    fs_.AttachFile("/Documents", path);

    CompareResults("main.cpp", 3);
}

TEST_F(SearchTests, FindNestedFile) {
    fs_.CreateFolder("/", "Documents");
    fs_.CreateFolder("/Documents", "University");
    fs_.CreateFolder("/Documents/University", "Math");

    fs_.AttachFile(
        "/Documents/University/Math",
        CreateFile("notes.txt")
    );

    CompareResults("notes.txt", 1);

    auto paths = fs_.SearchIndexed("notes.txt");

    ASSERT_NE(paths, nullptr);

    EXPECT_TRUE(
        paths->Contains("/Documents/University/Math/notes.txt")
    );
}

TEST_F(SearchTests, IgnoreDirectories) {
    fs_.CreateFolder("/", "main.cpp");

    CompareResults("main.cpp", 0);
}

TEST_F(SearchTests, IndexAfterAttachment) {
    CompareResults("main.cpp", 0);

    fs_.AttachFile("/", CreateFile("main.cpp"));

    CompareResults("main.cpp", 1);
}

TEST_F(SearchTests, IndexAfterFileRename) {
    fs_.AttachFile("/", CreateFile("main.cpp"));

    CompareResults("main.cpp", 1);

    fs_.Rename("/", "main.cpp", "app.cpp");

    CompareResults("main.cpp", 0);
    CompareResults("app.cpp", 1);
}

TEST_F(SearchTests, IndexAfterDirectoryRename) {
    fs_.CreateFolder("/", "Documents");
    fs_.AttachFile("/Documents", CreateFile("main.cpp"));

    CompareResults("main.cpp", 1);

    fs_.Rename("/", "Documents", "Projects");

    CompareResults("main.cpp", 1);

    auto paths = fs_.SearchIndexed("main.cpp");

    ASSERT_NE(paths, nullptr);

    EXPECT_FALSE(paths->Contains("/Documents/main.cpp"));
    EXPECT_TRUE(paths->Contains("/Projects/main.cpp"));
}

TEST_F(SearchTests, IndexAfterFileMove) {
    fs_.CreateFolder("/", "Projects");
    fs_.AttachFile("/", CreateFile("main.cpp"));

    CompareResults("main.cpp", 1);

    fs_.Move("/", "main.cpp", "/Projects");

    CompareResults("main.cpp", 1);

    auto paths = fs_.SearchIndexed("main.cpp");

    ASSERT_NE(paths, nullptr);

    EXPECT_FALSE(paths->Contains("/main.cpp"));
    EXPECT_TRUE(paths->Contains("/Projects/main.cpp"));
}

TEST_F(SearchTests, IndexAfterDirectoryMove) {
    fs_.CreateFolder("/", "Documents");
    fs_.CreateFolder("/", "Projects");
    fs_.AttachFile("/Documents", CreateFile("main.cpp"));

    CompareResults("main.cpp", 1);

    fs_.Move("/", "Documents", "/Projects");

    CompareResults("main.cpp", 1);

    auto paths = fs_.SearchIndexed("main.cpp");

    ASSERT_NE(paths, nullptr);

    EXPECT_FALSE(paths->Contains("/Documents/main.cpp"));
    EXPECT_TRUE(paths->Contains("/Projects/Documents/main.cpp"));
}

TEST_F(SearchTests, IndexAfterFileRemoval) {
    fs_.AttachFile("/", CreateFile("main.cpp"));

    CompareResults("main.cpp", 1);

    fs_.Remove("/", "main.cpp");

    CompareResults("main.cpp", 0);
}

TEST_F(SearchTests, IndexAfterDirectoryRemoval) {
    fs_.CreateFolder("/", "Documents");
    fs_.CreateFolder("/Documents", "Math");

    fs_.AttachFile("/Documents", CreateFile("main.cpp"));
    fs_.AttachFile("/Documents/Math", CreateFile("notes.txt"));

    CompareResults("main.cpp", 1);
    CompareResults("notes.txt", 1);

    fs_.Remove("/", "Documents");

    CompareResults("main.cpp", 0);
    CompareResults("notes.txt", 0);
}

TEST_F(SearchTests, RebuildIndex) {
    fs_.AttachFile("/", CreateFile("main.cpp"));

    fs_.BuildIndex();
    fs_.BuildIndex();
    fs_.BuildIndex();

    CompareResults("main.cpp", 1);
}

TEST_F(SearchTests, IndexAfterRemovingOneOfDuplicateFiles) {
    auto path = CreateFile("main.cpp");

    fs_.CreateFolder("/", "Projects");

    fs_.AttachFile("/", path);
    fs_.AttachFile("/Projects", path);

    CompareResults("main.cpp", 2);

    fs_.Remove("/", "main.cpp");

    CompareResults("main.cpp", 1);

    auto paths = fs_.SearchIndexed("main.cpp");

    ASSERT_NE(paths, nullptr);

    EXPECT_TRUE(paths->Contains("/Projects/main.cpp"));
}