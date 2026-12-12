#pragma once

#include <string>

class Directory;
class FileSystem;
class FileSystemNode;

class Console {
public:
    explicit Console(FileSystem& fileSystem);
    void Run();

private:
    bool ExecuteCommand(const std::string& line);
    static void PrintDirectory(const Directory& directory);
    static void PrintTree(const FileSystemNode& node, int depth = 0);

    FileSystem& fileSystem_;
};
