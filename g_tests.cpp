//
// Created by FYM980 on 12.12.2026.
//
#include "FileSystem.h"
#include "FileSystemStorage.h"
#include <gtest/gtest.h>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <system_error>

namespace {

class TemporaryDirectory {
public:
    TemporaryDirectory() {
        const auto base = std::filesystem::temp_directory_path();
        const auto timestamp = std::chrono::steady_clock::now().time_since_epoch().count();
        const auto prefix = "filesystem-tests-" + std::to_string(timestamp) + "-";
        for (unsigned attempt = 0; ; ++attempt) {
            path_ = base / (prefix + std::to_string(attempt));
            if (std::filesystem::create_directory(path_)) {
                break;
            }
        }
    }

    ~TemporaryDirectory() {
        std::error_code error;
        std::filesystem::remove_all(path_, error);
    }

    TemporaryDirectory(const TemporaryDirectory&) = delete;
    TemporaryDirectory& operator=(const TemporaryDirectory&) = delete;

    const std::filesystem::path& GetPath() const {
        return path_;
    }

private:
    std::filesystem::path path_;
};

}  // namespace

TEST(Navigation, ResolvesAbsoluteAndRelativePathsToListChildren) {
    FileSystem fs;
    fs.MakeDirectory("/projects");
    fs.MakeDirectory("/projects/course");
    fs.MakeDirectory("/projects/course/src");
    fs.MakeDirectory("/projects/notes");

    fs.ChangeDirectory("/projects/course");
    EXPECT_EQ(fs.ListDirectory().GetChildren().count("src"), 1u);
    fs.ChangeDirectory("./src/../..");

    const auto& children = fs.ListDirectory().GetChildren();
    EXPECT_EQ(children.size(), 2u);
    EXPECT_EQ(children.count("course"), 1u);
    EXPECT_EQ(children.count("notes"), 1u);
}

TEST(Navigation, FailedChangeDirectoryKeepsRelativePathsInOriginalDirectory) {
    FileSystem fs;
    fs.MakeDirectory("/home");
    fs.MakeDirectory("/other");
    fs.WriteFile("/home/note", "home content");
    fs.ChangeDirectory("/home");

    EXPECT_THROW(fs.ChangeDirectory("../other/missing"), std::runtime_error);
    EXPECT_EQ(fs.ReadFile("note"), "home content");
}

TEST(Navigation, MakeDirectoryWithMissingParentLeavesExistingDirectoryEmpty) {
    FileSystem fs;
    fs.MakeDirectory("/projects");

    EXPECT_THROW(fs.MakeDirectory("/projects/missing/leaf"), std::runtime_error);
    EXPECT_TRUE(fs.ListDirectory("/projects").IsEmpty());
}

TEST(Files, CreateFileStartsEmptyAndRejectsReplacingExistingContent) {
    FileSystem fs;
    fs.CreateFile("note");
    EXPECT_TRUE(fs.ReadFile("note").empty());
    fs.WriteFile("note", "keep this");

    EXPECT_THROW(fs.CreateFile("note"), std::runtime_error);
    EXPECT_EQ(fs.ReadFile("note"), "keep this");
}

TEST(Files, WriteFileCreatesThenReplacesEntireContent) {
    FileSystem fs;
    fs.WriteFile("note", "first version with several words");
    EXPECT_EQ(fs.ReadFile("note"), "first version with several words");

    fs.WriteFile("note", "updated");
    EXPECT_EQ(fs.ReadFile("note"), "updated");
}

TEST(Files, RejectsDirectoryAsFileAndFileAsParent) {
    FileSystem fs;
    fs.MakeDirectory("folder");
    fs.WriteFile("note", "original");

    EXPECT_THROW(fs.ReadFile("folder"), std::runtime_error);
    EXPECT_THROW(fs.WriteFile("folder", "invalid"), std::runtime_error);
    EXPECT_THROW(fs.ListDirectory("note/.."), std::runtime_error);
    EXPECT_TRUE(fs.ListDirectory("folder").IsEmpty());
    EXPECT_EQ(fs.ReadFile("note"), "original");
}

TEST(Removal, RemovesOnlyFilesAndKeepsNeighboringEntries) {
    FileSystem fs;
    fs.CreateFile("discard");
    fs.MakeDirectory("folder");
    fs.WriteFile("keep", "neighbor");

    fs.RemoveFile("discard");
    EXPECT_THROW(fs.ReadFile("discard"), std::runtime_error);
    EXPECT_THROW(fs.RemoveFile("folder"), std::runtime_error);
    EXPECT_TRUE(fs.ListDirectory("folder").IsEmpty());
    EXPECT_EQ(fs.ReadFile("keep"), "neighbor");
}

TEST(Removal, RemovesNonEmptyDirectoryOnlyWhenRecursive) {
    FileSystem fs;
    fs.MakeDirectory("/discard");
    fs.MakeDirectory("/discard/nested");
    fs.WriteFile("/discard/nested/note", "discarded");
    fs.MakeDirectory("/keep");
    fs.WriteFile("/keep/note", "neighbor");

    EXPECT_THROW(fs.RemoveDirectory("/discard"), std::runtime_error);
    EXPECT_EQ(fs.ReadFile("/discard/nested/note"), "discarded");
    fs.RemoveDirectory("/discard", true);
    EXPECT_EQ(fs.ListDirectory("/").GetChildren().count("discard"), 0u);
    EXPECT_THROW(fs.ReadFile("/discard/nested/note"), std::runtime_error);
    EXPECT_EQ(fs.ReadFile("/keep/note"), "neighbor");
}

TEST(Removal, RejectsRecursiveRemovalOfWorkingDirectoryAncestor) {
    FileSystem fs;
    fs.MakeDirectory("/parent");
    fs.MakeDirectory("/parent/work");
    fs.WriteFile("/parent/work/note", "still here");
    fs.ChangeDirectory("/parent/work");
    const auto* working = &fs.ListDirectory();

    EXPECT_THROW(fs.RemoveDirectory("/parent", true), std::runtime_error);
    EXPECT_EQ(&fs.ListDirectory(), working);
    EXPECT_EQ(fs.ReadFile("note"), "still here");
}

TEST(Transfer, CopyKeepsContentIndependentAndParentsInsideCopy) {
    FileSystem fs;
    fs.MakeDirectory("/source");
    fs.MakeDirectory("/source/nested");
    fs.WriteFile("/source/nested/note", "original");

    fs.Copy("/source", "/copy");
    EXPECT_EQ(fs.ReadFile("/copy/nested/note"), "original");
    fs.WriteFile("/copy/nested/note", "changed copy");
    EXPECT_EQ(fs.ReadFile("/source/nested/note"), "original");
    EXPECT_EQ(fs.ReadFile("/copy/nested/note"), "changed copy");

    fs.ChangeDirectory("/copy/nested");
    fs.ChangeDirectory("..");
    EXPECT_EQ(&fs.ListDirectory(), &fs.ListDirectory("/copy"));
}

TEST(Transfer, MovesAndRenamesAncestorWithoutReplacingWorkingDirectory) {
    FileSystem fs;
    fs.MakeDirectory("/source");
    fs.MakeDirectory("/source/work");
    fs.MakeDirectory("/destination");
    fs.WriteFile("/source/work/note", "still here");
    fs.ChangeDirectory("/source/work");
    const auto* working = &fs.ListDirectory();
    const auto* source = &fs.ListDirectory("/source");

    fs.Move("/source", "/destination/renamed");

    EXPECT_EQ(&fs.ListDirectory("/destination/renamed"), source);
    EXPECT_EQ(&fs.ListDirectory("/destination/renamed/work"), working);
    EXPECT_EQ(&fs.ListDirectory(), working);
    EXPECT_EQ(fs.ReadFile("note"), "still here");
    EXPECT_THROW(fs.ListDirectory("/source"), std::runtime_error);
    fs.ChangeDirectory("../..");
    EXPECT_EQ(&fs.ListDirectory(), &fs.ListDirectory("/destination"));
}

TEST(Transfer, MoveWithNameConflictPreservesBothFiles) {
    FileSystem fs;
    fs.MakeDirectory("/source");
    fs.MakeDirectory("/target");
    fs.WriteFile("/source/note", "source content");
    fs.WriteFile("/target/note", "target content");

    EXPECT_THROW(fs.Move("/source/note", "/target"), std::runtime_error);
    EXPECT_EQ(fs.ReadFile("/source/note"), "source content");
    EXPECT_EQ(fs.ReadFile("/target/note"), "target content");
}

TEST(Transfer, RejectsMoveIntoDescendantAndPreservesOriginalSubtree) {
    FileSystem fs;
    fs.MakeDirectory("/source");
    fs.MakeDirectory("/source/nested");
    fs.WriteFile("/source/nested/note", "original");

    EXPECT_THROW(fs.Move("/source", "/source/nested/renamed"), std::runtime_error);
    EXPECT_EQ(fs.ReadFile("/source/nested/note"), "original");
    EXPECT_EQ(fs.ListDirectory("/source/nested").GetChildren().count("renamed"), 0u);
}

TEST(Storage, RestoresExactContentsAndNavigationFromRoot) {
    const TemporaryDirectory directory;
    const auto path = directory.GetPath() / "filesystem.dat";
    const std::string text = R"(Path C:\course\notes contains "quoted text")";
    FileSystem original;
    original.MakeDirectory("/docs");
    original.MakeDirectory("/docs/notes");
    original.CreateFile("/docs/notes/empty");
    original.WriteFile("/docs/notes/text", text);
    original.ChangeDirectory("/docs/notes");
    FileSystemStorage::Save(path, original.GetRoot());

    FileSystem restored;
    restored.RestoreTree(FileSystemStorage::Load(path));
    EXPECT_EQ(&restored.ListDirectory(), &restored.GetRoot());
    EXPECT_TRUE(restored.ReadFile("docs/notes/empty").empty());
    EXPECT_EQ(restored.ReadFile("docs/notes/text"), text);
    restored.ChangeDirectory("docs/notes");
    restored.ChangeDirectory("..");
    EXPECT_EQ(&restored.ListDirectory(), &restored.ListDirectory("/docs"));
    ASSERT_EQ(restored.ListDirectory().GetParent(), &restored.GetRoot());
    restored.ChangeDirectory("..");
    EXPECT_EQ(&restored.ListDirectory(), &restored.GetRoot());
}

TEST(Storage, RejectsTruncatedSaveWithoutChangingTreeOrSavedBytes) {
    const TemporaryDirectory directory;
    const auto path = directory.GetPath() / "filesystem.dat";
    const std::string truncated = "D \"\" 1\nF \"note\" \"unfinished";
    {
        std::ofstream output(path, std::ios::binary);
        output << truncated;
        output.close();
        ASSERT_TRUE(output);
    }
    FileSystem fs;
    fs.WriteFile("existing", "original");

    EXPECT_THROW(fs.RestoreTree(FileSystemStorage::Load(path)), std::runtime_error);
    EXPECT_EQ(fs.ReadFile("existing"), "original");
    EXPECT_EQ(fs.ListDirectory("/").GetChildren().size(), 1u);

    std::ifstream input(path, std::ios::binary);
    ASSERT_TRUE(input);
    const std::string savedBytes{std::istreambuf_iterator<char>(input),
                                 std::istreambuf_iterator<char>()};
    EXPECT_EQ(savedBytes, truncated);
}
