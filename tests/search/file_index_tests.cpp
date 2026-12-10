#include <gtest/gtest.h>
#include "search/file_index.h"

TEST(FileIndexTests, EmptyIndex) {
    FileIndex index;

    EXPECT_TRUE(index.IsEmpty());
    EXPECT_EQ(index.GetCount(), 0u);
    EXPECT_EQ(index.Find("main.cpp"), nullptr);
}

TEST(FileIndexTests, AddFile) {
    FileIndex index;

    index.Add("main.cpp", "/Projects/main.cpp");

    auto paths = index.Find("main.cpp");

    ASSERT_NE(paths, nullptr);

    EXPECT_TRUE(paths->Contains("/Projects/main.cpp"));
    EXPECT_EQ(paths->size(), 1u);
    EXPECT_EQ(index.GetCount(), 1u);
}

TEST(FileIndexTests, SameNameDifferentPaths) {
    FileIndex index;

    index.Add("main.cpp", "/Projects/main.cpp");
    index.Add("main.cpp", "/Documents/main.cpp");

    auto paths = index.Find("main.cpp");

    ASSERT_NE(paths, nullptr);

    EXPECT_EQ(index.GetCount(), 1u);
    EXPECT_EQ(paths->size(), 2u);
    EXPECT_TRUE(paths->Contains("/Projects/main.cpp"));
    EXPECT_TRUE(paths->Contains("/Documents/main.cpp"));
}

TEST(FileIndexTests, DifferentNames) {
    FileIndex index;

    index.Add("main.cpp", "/Projects/main.cpp");
    index.Add("notes.txt", "/Documents/notes.txt");

    EXPECT_EQ(index.GetCount(), 2u);
    EXPECT_NE(index.Find("main.cpp"), nullptr);
    EXPECT_NE(index.Find("notes.txt"), nullptr);
}

TEST(FileIndexTests, RejectDuplicatePath) {
    FileIndex index;

    index.Add("main.cpp", "/main.cpp");
    index.Add("main.cpp", "/main.cpp");

    auto paths = index.Find("main.cpp");

    ASSERT_NE(paths, nullptr);

    EXPECT_EQ(paths->size(), 1u);
}

TEST(FileIndexTests, RemovePath) {
    FileIndex index;

    index.Add("main.cpp", "/Projects/main.cpp");
    index.Add("main.cpp", "/Documents/main.cpp");

    EXPECT_TRUE(
        index.Remove("main.cpp", "/Projects/main.cpp")
    );

    auto paths = index.Find("main.cpp");

    ASSERT_NE(paths, nullptr);

    EXPECT_EQ(paths->size(), 1u);
    EXPECT_FALSE(paths->Contains("/Projects/main.cpp"));
    EXPECT_TRUE(paths->Contains("/Documents/main.cpp"));
}

TEST(FileIndexTests, RemoveLastPath) {
    FileIndex index;

    index.Add("main.cpp", "/main.cpp");

    EXPECT_TRUE(index.Remove("main.cpp", "/main.cpp"));
    EXPECT_EQ(index.Find("main.cpp"), nullptr);
    EXPECT_TRUE(index.IsEmpty());
}

TEST(FileIndexTests, RemoveMissingPath) {
    FileIndex index;

    index.Add("main.cpp", "/main.cpp");

    EXPECT_FALSE(index.Remove("main.cpp", "/missing/main.cpp"));
    EXPECT_FALSE(index.Remove("missing.txt", "/missing.txt"));
    EXPECT_EQ(index.GetCount(), 1u);
}

TEST(FileIndexTests, ClearIndex) {
    FileIndex index;

    index.Add("main.cpp", "/main.cpp");
    index.Add("notes.txt", "/notes.txt");

    index.Clear();

    EXPECT_TRUE(index.IsEmpty());
    EXPECT_EQ(index.GetCount(), 0u);
    EXPECT_EQ(index.Find("main.cpp"), nullptr);
}