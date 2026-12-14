//
// Created by FYM980 on 23.11.2026.
//


#pragma once

#include <map>
#include <memory>
#include <string>

class Directory;

class FileSystemNode {
public:
    explicit FileSystemNode(std::string name);
    virtual ~FileSystemNode() = default;
    FileSystemNode(const FileSystemNode&) = delete;
    FileSystemNode& operator=(const FileSystemNode&) = delete;
    FileSystemNode(FileSystemNode&&) = delete;
    FileSystemNode& operator=(FileSystemNode&&) = delete;

    const std::string& GetName() const;
    Directory* GetParent() const;
    static bool IsValidName(const std::string& name);

    virtual bool IsDirectory() const = 0;
    virtual std::unique_ptr<FileSystemNode> Clone(const std::string& name) const = 0;

private:
    std::string name_;
    Directory* parent_ = nullptr;

    friend class Directory;
};

class File : public FileSystemNode {
public:
    File(std::string name, std::string content = "");

    bool IsDirectory() const override;
    std::unique_ptr<FileSystemNode> Clone(const std::string& name) const override;
    const std::string& GetContent() const;
    void SetContent(std::string content);

private:
    std::string content_;

};

class Directory : public FileSystemNode {
public:
    explicit Directory(std::string name);

    bool IsDirectory() const override;
    std::unique_ptr<FileSystemNode> Clone(const std::string& name) const override;
    bool AddChild(std::unique_ptr<FileSystemNode> child);
    FileSystemNode* FindChild(const std::string& name);
    void RemoveChild(const std::string& name);
    bool IsEmpty() const;

    const std::map<std::string,
        std::unique_ptr<FileSystemNode>>& GetChildren() const;

private:
    bool TransferChild(const std::string& name, Directory& destination, std::string newName);
    void ReplaceChildren(Directory& source);

    std::map<std::string,
        std::unique_ptr<FileSystemNode>> children_;

    friend class FileSystem;
};

