#include "FileSystem.h"
#include <memory>
#include <sstream>
#include <stdexcept>
#include <utility>

void FileSystem::ChangeDirectory(const std::string& path) {
    current_ = &ResolveDirectory(path);
}

const Directory& FileSystem::ListDirectory(const std::string& path) {
    return ResolveDirectory(path);
}

void FileSystem::MakeDirectory(const std::string& path) {
    auto [parent, name] = ResolveParentAndName(path, "Error: invalid directory name");
    AddNode(parent, std::make_unique<Directory>(std::move(name)));
}

void FileSystem::CreateFile(const std::string& path) {
    StoreFile(path, "", false);
}

void FileSystem::WriteFile(const std::string& path, std::string content) {
    StoreFile(path, std::move(content), true);
}

const std::string& FileSystem::ReadFile(const std::string& path) {
    return RequireFile(ResolveNode(path), path).GetContent();
}

void FileSystem::RemoveFile(const std::string& path) {
    auto& file = RequireFile(ResolveNode(path), path);
    file.GetParent()->RemoveChild(file.GetName());
}

void FileSystem::RemoveDirectory(const std::string& path, bool recursive) {
    auto& directory = ResolveDirectory(path);
    auto* parent = directory.GetParent();
    if (!parent) {
        throw std::runtime_error("Error: cannot remove the root directory");
    }

    if (IsAncestorOrSelf(directory, *current_)) {
        throw std::runtime_error(
            "Error: cannot remove the current directory or one of its ancestors");
    }

    if (!recursive && !directory.IsEmpty()) {
        throw std::runtime_error("Error: directory is not empty: " + path);
    }

    parent->RemoveChild(directory.GetName());
}

void FileSystem::Copy(const std::string& source, const std::string& destination) {
    const auto [node, parent, name] = ResolveTransfer(source, destination, "copy");
    AddNode(parent, node.Clone(name));
}

void FileSystem::Move(const std::string& source, const std::string& destination) {
    auto [node, parent, name] = ResolveTransfer(source, destination, "move");
    if (!node.GetParent()->TransferChild(node.GetName(), parent, std::move(name))) {
        throw std::runtime_error("Error: could not move element");
    }
}

const Directory& FileSystem::GetRoot() const {
    return root_;
}

void FileSystem::RestoreTree(std::unique_ptr<Directory> restoredRoot) {
    if (restoredRoot) {
        current_ = &root_;
        root_.ReplaceChildren(*restoredRoot);
    }
}

FileSystemNode& FileSystem::ResolveNode(const std::string& path) {
    if (path.empty()) {
        throw std::runtime_error("Error: empty path");
    }

    FileSystemNode* node = path.front() == '/' ? &root_ : current_;
    std::istringstream input(path);
    input.exceptions(std::ios::badbit);
    std::string component;
    while (std::getline(input, component, '/')) {
        if (component.empty()) {
            continue;
        }

        auto& directory = RequireDirectory(*node);
        if (component == ".") {
            continue;
        }
        if (component == "..") {
            node = directory.GetParent();
            if (!node) {
                throw std::runtime_error(
                    u8"Вы уже находитесь в первоначальном каталоге файловой системы");
            }
        } else {
            node = directory.FindChild(component);
            if (!node) {
                throw std::runtime_error("Error: element not found: " + component);
            }
        }
    }

    return *node;
}

Directory& FileSystem::ResolveDirectory(const std::string& path) {
    return RequireDirectory(ResolveNode(path));
}

std::pair<Directory&, std::string> FileSystem::ResolveParentAndName(
    const std::string& path, const char* invalidNameMessage) {
    auto [parentPath, name] = SplitParentAndName(path);
    if (!FileSystemNode::IsValidName(name)) {
        throw std::runtime_error(invalidNameMessage);
    }
    return {ResolveDirectory(parentPath), std::move(name)};
}

std::pair<Directory&, std::string> FileSystem::ResolveDestination(
    const std::string& path, const std::string& sourceName) {
    if (path.empty() || path.back() == '/') {
        return {ResolveDirectory(path), sourceName};
    }

    auto [parentPath, name] = SplitParentAndName(path);
    if (!FileSystemNode::IsValidName(name)) {
        return {ResolveDirectory(path), sourceName};
    }

    auto& parent = ResolveDirectory(parentPath);
    if (auto* existing = parent.FindChild(name)) {
        return {RequireDirectory(*existing), sourceName};
    }
    return {parent, std::move(name)};
}

std::tuple<FileSystemNode&, Directory&, std::string> FileSystem::ResolveTransfer(
    const std::string& source, const std::string& destination, const char* action) {
    auto& node = ResolveNode(source);
    if (&node == &root_) {
        throw std::runtime_error(std::string("Error: cannot ") + action + " the root directory");
    }

    auto [parent, name] = ResolveDestination(destination, node.GetName());
    if (IsAncestorOrSelf(node, parent)) {
        throw std::runtime_error(std::string("Error: cannot ") + action +
                                 " a directory into itself or its descendant");
    }
    if (parent.FindChild(name)) {
        throw std::runtime_error("Error: element already exists");
    }

    return {node, parent, std::move(name)};
}

std::pair<std::string, std::string> FileSystem::SplitParentAndName(const std::string& path) {
    const auto nameEnd = path.find_last_not_of('/');
    if (nameEnd == std::string::npos) {
        return {};
    }

    const auto separator = path.rfind('/', nameEnd);
    const auto nameStart = separator == std::string::npos ? 0 : separator + 1;
    return {nameStart == 0 ? "." : path.substr(0, nameStart),
            path.substr(nameStart, nameEnd - nameStart + 1)};
}

bool FileSystem::IsAncestorOrSelf(const FileSystemNode& node, const Directory& directory) {
    for (const auto* ancestor = &directory; ancestor; ancestor = ancestor->GetParent()) {
        if (ancestor == &node) {
            return true;
        }
    }
    return false;
}

void FileSystem::StoreFile(const std::string& path, std::string content, bool overwrite) {
    auto [parent, name] = ResolveParentAndName(path, "Error: invalid file name");
    if (overwrite) {
        if (auto* node = parent.FindChild(name)) {
            RequireFile(*node, path).SetContent(std::move(content));
            return;
        }
    }

    AddNode(parent, std::make_unique<File>(std::move(name), std::move(content)));
}

Directory& FileSystem::RequireDirectory(FileSystemNode& node) {
    if (!node.IsDirectory()) {
        throw std::runtime_error("Error: not a directory: " + node.GetName());
    }
    return static_cast<Directory&>(node);
}

File& FileSystem::RequireFile(FileSystemNode& node, const std::string& path) {
    if (node.IsDirectory()) {
        throw std::runtime_error("Error: not a file: " + path);
    }
    return static_cast<File&>(node);
}

void FileSystem::AddNode(Directory& parent, std::unique_ptr<FileSystemNode> node) {
    if (!parent.AddChild(std::move(node))) {
        throw std::runtime_error("Error: element already exists");
    }
}
