//
// Created by FYM980 on 23.11.2026.
//


#include "Nodes.h"
#include <utility>

// FileSystemNode

FileSystemNode::FileSystemNode(std::string name)
    : name_(std::move(name)) {}

const std::string& FileSystemNode::GetName() const {
    return name_;
}

Directory* FileSystemNode::GetParent() const {
    return parent_;
}

bool FileSystemNode::IsValidName(const std::string& name) {
    return !name.empty() && name != "." && name != ".." &&
           name.find('/') == std::string::npos;
}

// File

File::File(std::string name, std::string content)
    : FileSystemNode(std::move(name)),
      content_(std::move(content)) {}

bool File::IsDirectory() const {
    return false;
}

std::unique_ptr<FileSystemNode> File::Clone(const std::string& name) const {
    return std::make_unique<File>(name, content_);
}

const std::string& File::GetContent() const {
    return content_;
}

void File::SetContent(std::string content) {
    content_ = std::move(content);
}

// Directory

Directory::Directory(std::string name)
    : FileSystemNode(std::move(name)) {}

bool Directory::IsDirectory() const {
    return true;
}

std::unique_ptr<FileSystemNode> Directory::Clone(const std::string& name) const {
    auto copy = std::make_unique<Directory>(name);
    for (const auto& [childName, child] : children_) {
        copy->AddChild(child->Clone(childName));
    }
    return copy;
}

bool Directory::AddChild(std::unique_ptr<FileSystemNode> child) {
    if (!child) {
        return false;
    }

    std::string name = child->GetName();

    if (children_.find(name) != children_.end()) {
        return false;
    }

    child->parent_ = this;
    children_.emplace(name, std::move(child));

    return true;
}

FileSystemNode* Directory::FindChild(const std::string& name) {
    const auto child = children_.find(name);
    return child == children_.end() ? nullptr : child->second.get();
}

void Directory::RemoveChild(const std::string& name) {
    const auto child = children_.find(name);
    if (child != children_.end()) {
        children_.erase(child);
    }
}

bool Directory::TransferChild(const std::string& name, Directory& destination, std::string newName) {
    const auto source = children_.find(name);
    if (source == children_.end()) {
        return false;
    }

    // Reserve the destination entry before transferring ownership.
    const auto [target, inserted] = destination.children_.try_emplace(newName);
    if (!inserted) {
        return false;
    }

    auto& node = *source->second;
    node.name_.swap(newName);
    node.parent_ = &destination;
    target->second = std::move(source->second);
    children_.erase(source);
    return true;
}

void Directory::ReplaceChildren(Directory& source) {
    children_ = std::move(source.children_);
    for (const auto& entry : children_) {
        entry.second->parent_ = this;
    }
}

bool Directory::IsEmpty() const {
    return children_.empty();
}

const std::map<std::string,
    std::unique_ptr<FileSystemNode>>&
Directory::GetChildren() const {
    return children_;
}
