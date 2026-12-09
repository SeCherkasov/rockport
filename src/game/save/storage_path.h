#pragma once

#include "game/file/filesystem/directory.h"
#include "game/save/storage.h"

#include <cstdio>

namespace nfs::save {

// Room for the resolved root, the save directory, a directory-search result,
// two separators and a terminator. Keep the slashes accepted by both platforms.
using StoragePath = char[sizeof(SaveStorageBackend::rootPath) +
                         sizeof(SaveStorageBackend::directoryName) +
                         sizeof(file::DirectoryEntry::name)];

inline const char* PathComponent(const char* part) {
    return part == nullptr ? "(null)" : part;
}

template <std::size_t Size>
void JoinStoragePath(char (&path)[Size], const char* first, const char* second) {
    std::snprintf(path, Size, "%s/%s", PathComponent(first), PathComponent(second));
}

template <std::size_t Size>
void JoinStoragePath(char (&path)[Size], const char* root,
                     const char* directory, const char* name) {
    std::snprintf(path, Size, "%s/%s/%s", PathComponent(root),
                  PathComponent(directory), PathComponent(name));
}

}  // namespace nfs::save
