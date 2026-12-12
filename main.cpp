//
// Created by FYM980 on 23.11.2026.
//


#include "Console.h"
#include "FileSystem.h"
#include "FileSystemStorage.h"
#include <exception>
#include <filesystem>
#include <iostream>

int main() {
    try {
        const std::filesystem::path storagePath = "filesystem.dat";
        FileSystem fileSystem;
        fileSystem.RestoreTree(FileSystemStorage::Load(storagePath));
        Console console(fileSystem);
        console.Run();
        FileSystemStorage::Save(storagePath, fileSystem.GetRoot());
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
