#include "FileSystemStorage.h"
#include <charconv>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <stdexcept>
#include <system_error>
#include <utility>

void FileSystemStorage::Save(const std::filesystem::path& path, const Directory& root) {
    namespace fs = std::filesystem;
    auto stagingDirectory = path;
    stagingDirectory += ".tmp." + std::to_string(
        std::chrono::steady_clock::now().time_since_epoch().count());
    const auto stagedFile = stagingDirectory / "state";

    std::error_code error;
    if (!fs::create_directory(stagingDirectory, error)) {
        throw std::runtime_error("Error: could not create a temporary directory for the save");
    }

    try {
        // Keep the text bytes unchanged by Windows stream translations.
        std::ofstream output(stagedFile, std::ios::binary);
        if (!output) {
            throw std::runtime_error("Error: could not open temporary file for writing");
        }
        WriteNode(output, root);
        output.close();
        if (!output) {
            throw std::runtime_error("Error: could not write file system data");
        }

        fs::rename(stagedFile, path, error);
        if (error) {
            throw std::runtime_error("Error: could not replace the file system save: " +
                                     error.message());
        }
    } catch (...) {
        fs::remove(stagedFile, error);
        fs::remove(stagingDirectory, error);
        throw;
    }
    fs::remove(stagingDirectory, error);
}

std::unique_ptr<Directory> FileSystemStorage::Load(const std::filesystem::path& path) {
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        std::error_code error;
        const auto status = std::filesystem::symlink_status(path, error);
        if (status.type() == std::filesystem::file_type::not_found &&
            (!error || error == std::errc::no_such_file_or_directory)) {
            return nullptr;
        }
        throw std::runtime_error("Error: could not open the file system save for reading");
    }

    try {
        input.exceptions(std::ios::badbit);
        std::string type;
        if (!(input >> type) || type != "D" || !ReadQuoted(input).empty()) {
            throw std::runtime_error(invalidFormatMessage_);
        }

        auto root = ReadDirectory(input, "");
        input >> std::ws;
        if (!input.eof()) {
            throw std::runtime_error(invalidFormatMessage_);
        }
        return root;
    } catch (const std::ios_base::failure&) {
        throw std::runtime_error("Error: could not read file system data");
    }
}

void FileSystemStorage::WriteNode(std::ostream& output, const FileSystemNode& node) {
    if (node.IsDirectory()) {
        const auto& directory = static_cast<const Directory&>(node);
        const auto& children = directory.GetChildren();
        output << "D " << std::quoted(node.GetName()) << ' ' << children.size() << '\n';
        for (const auto& entry : children) {
            WriteNode(output, *entry.second);
        }
    } else {
        const auto& file = static_cast<const File&>(node);
        output << "F " << std::quoted(node.GetName()) << ' '
               << std::quoted(file.GetContent()) << '\n';
    }
}

std::unique_ptr<FileSystemNode> FileSystemStorage::ReadNode(std::istream& input) {
    std::string type;
    if (!(input >> type) || (type != "D" && type != "F")) {
        throw std::runtime_error(invalidFormatMessage_);
    }
    auto name = ReadQuoted(input);
    if (!FileSystemNode::IsValidName(name)) {
        throw std::runtime_error(invalidFormatMessage_);
    }

    if (type == "D") {
        return ReadDirectory(input, std::move(name));
    }
    return std::make_unique<File>(std::move(name), ReadQuoted(input));
}

std::unique_ptr<Directory> FileSystemStorage::ReadDirectory(std::istream& input, std::string name) {
    std::string countText;
    if (!(input >> countText)) {
        throw std::runtime_error(invalidFormatMessage_);
    }
    std::size_t count = 0;
    const auto* end = countText.data() + countText.size();
    const auto result = std::from_chars(countText.data(), end, count);
    if (result.ec != std::errc{} || result.ptr != end) {
        throw std::runtime_error(invalidFormatMessage_);
    }

    auto directory = std::make_unique<Directory>(std::move(name));
    for (std::size_t i = 0; i < count; ++i) {
        if (!directory->AddChild(ReadNode(input))) {
            throw std::runtime_error(invalidFormatMessage_);
        }
    }
    return directory;
}

std::string FileSystemStorage::ReadQuoted(std::istream& input) {
    std::string value;
    if ((input >> std::ws).peek() != '"' || !(input >> std::quoted(value))) {
        throw std::runtime_error(invalidFormatMessage_);
    }
    return value;
}
