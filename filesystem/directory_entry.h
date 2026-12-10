#pragma once
#include <memory>
#include <string>

class VirtualFile;
class Directory;

struct DirectoryEntry {
    std::string name;
    std::shared_ptr<VirtualFile> file;
    std::shared_ptr<Directory> directory;
};
