#pragma once

#include "Nodes.h"
#include <filesystem>
#include <iosfwd>
#include <memory>
#include <string>

class FileSystemStorage {
public:
    static void Save(const std::filesystem::path& path, const Directory& root);
    static std::unique_ptr<Directory> Load(const std::filesystem::path& path);

private:
    static void WriteNode(std::ostream& output, const FileSystemNode& node);
    static std::unique_ptr<FileSystemNode> ReadNode(std::istream& input);
    static std::unique_ptr<Directory> ReadDirectory(std::istream& input, std::string name);
    static std::string ReadQuoted(std::istream& input);

    static constexpr char invalidFormatMessage_[] = "Error: invalid or incomplete file system data";
};
