#include "Console.h"
#include "FileSystem.h"
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <utility>

Console::Console(FileSystem& fileSystem)
    : fileSystem_(fileSystem) {}

void Console::Run() {
    std::cout << "File System Simulator\n";
    std::cout << "Commands: mkdir <path>, cd <path>, ls [path], touch <path>, "
                 "write <path> <text>, cat <path>, rm <path>, rmdir [-r] <path>, "
                 "cp <source> <destination>, mv <source> <destination>, tree, exit\n";

    std::string line;
    while (true) {
        std::cout << "> ";
        if (!std::getline(std::cin, line)) {
            break;
        }

        try {
            if (!ExecuteCommand(line)) {
                break;
            }
        } catch (const std::runtime_error& error) {
            std::cerr << error.what() << '\n';
        }
    }
}

bool Console::ExecuteCommand(const std::string& line) {
    std::istringstream input(line);
    std::string command;
    if (!(input >> command)) {
        return true;
    }
    if (command == "exit") {
        return false;
    }

    if (command == "tree") {
        PrintTree(fileSystem_.GetRoot());
    } else if (command == "write") {
        std::string path;
        std::string content;
        if (!(input >> path) || !std::getline(input >> std::ws, content)) {
            throw std::runtime_error("Error: usage: write <path> <text>");
        }
        fileSystem_.WriteFile(path, std::move(content));
    } else if (command == "rmdir") {
        std::string path;
        std::string extra;
        input >> path;
        const bool recursive = path == "-r";
        if (path.empty() || (recursive && !(input >> path)) || (input >> extra)) {
            throw std::runtime_error("Error: usage: rmdir [-r] <path>");
        }
        fileSystem_.RemoveDirectory(path, recursive);
        std::cout << "Directory removed: " << path << '\n';
    } else if (command == "cp" || command == "mv") {
        std::string source;
        std::string destination;
        std::string extra;
        if (!(input >> source >> destination) || (input >> extra)) {
            throw std::runtime_error("Error: usage: " + command + " <source> <destination>");
        }
        if (command == "cp") {
            fileSystem_.Copy(source, destination);
            std::cout << "Copied: ";
        } else {
            fileSystem_.Move(source, destination);
            std::cout << "Moved: ";
        }
        std::cout << source << " -> " << destination << '\n';
    } else if (command == "mkdir" || command == "cd" || command == "ls" ||
               command == "touch" || command == "cat" || command == "rm") {
        std::string path;
        std::string extra;
        const bool hasPath = static_cast<bool>(input >> path);
        if ((!hasPath && command != "ls") || (input >> extra)) {
            const std::string usage = command == "ls" ? " [path]" : " <path>";
            throw std::runtime_error("Error: usage: " + command + usage);
        }

        if (command == "mkdir") {
            fileSystem_.MakeDirectory(path);
            std::cout << "Directory created: " << path << '\n';
        } else if (command == "cd") {
            fileSystem_.ChangeDirectory(path);
        } else if (command == "ls") {
            PrintDirectory(hasPath ? fileSystem_.ListDirectory(path)
                                   : fileSystem_.ListDirectory());
        } else if (command == "touch") {
            fileSystem_.CreateFile(path);
            std::cout << "File created: " << path << '\n';
        } else if (command == "rm") {
            fileSystem_.RemoveFile(path);
            std::cout << "File removed: " << path << '\n';
        } else {
            std::cout << fileSystem_.ReadFile(path) << '\n';
        }
    } else {
        throw std::runtime_error("Error: unknown command");
    }

    return true;
}

void Console::PrintDirectory(const Directory& directory) {
    for (const auto& entry : directory.GetChildren()) {
        std::cout << entry.first << (entry.second->IsDirectory() ? "/" : "") << '\n';
    }
}

void Console::PrintTree(const FileSystemNode& node, int depth) {
    std::cout << std::string(depth * 2, ' ') << node.GetName()
              << (node.IsDirectory() ? "/" : "") << '\n';

    if (node.IsDirectory()) {
        const auto& directory = static_cast<const Directory&>(node);
        for (const auto& entry : directory.GetChildren()) {
            PrintTree(*entry.second, depth + 1);
        }
    }
}
