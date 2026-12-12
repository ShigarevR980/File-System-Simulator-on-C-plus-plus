#pragma once

#include "Nodes.h"
#include <memory>
#include <string>
#include <tuple>
#include <utility>

class FileSystem {
public:
    FileSystem() = default;
    FileSystem(const FileSystem&) = delete;
    FileSystem& operator=(const FileSystem&) = delete;
    FileSystem(FileSystem&&) = delete;
    FileSystem& operator=(FileSystem&&) = delete;

    void ChangeDirectory(const std::string& path);
    const Directory& ListDirectory(const std::string& path = ".");
    void MakeDirectory(const std::string& path);
    void CreateFile(const std::string& path);
    void WriteFile(const std::string& path, std::string content);
    const std::string& ReadFile(const std::string& path);
    void RemoveFile(const std::string& path);
    void RemoveDirectory(const std::string& path, bool recursive = false);
    void Copy(const std::string& source, const std::string& destination);
    void Move(const std::string& source, const std::string& destination);
    const Directory& GetRoot() const;
    void RestoreTree(std::unique_ptr<Directory> restoredRoot);

private:
    FileSystemNode& ResolveNode(const std::string& path);
    Directory& ResolveDirectory(const std::string& path);
    std::pair<Directory&, std::string> ResolveParentAndName(
        const std::string& path, const char* invalidNameMessage);
    std::pair<Directory&, std::string> ResolveDestination(
        const std::string& path, const std::string& sourceName);
    std::tuple<FileSystemNode&, Directory&, std::string> ResolveTransfer(
        const std::string& source, const std::string& destination, const char* action);
    void StoreFile(const std::string& path, std::string content, bool overwrite);

    static std::pair<std::string, std::string> SplitParentAndName(const std::string& path);
    static bool IsAncestorOrSelf(const FileSystemNode& node, const Directory& directory);
    static Directory& RequireDirectory(FileSystemNode& node);
    static File& RequireFile(FileSystemNode& node, const std::string& path);
    static void AddNode(Directory& parent, std::unique_ptr<FileSystemNode> node);

    Directory root_{""};
    Directory* current_ = &root_;
};
