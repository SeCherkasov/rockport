#pragma once

#include <cstddef>

namespace nfs::file {
struct FileTimestamp {
    unsigned low;
    unsigned high;
    static int ToLocalSeconds(const FileTimestamp* timestamp);
};
static_assert(sizeof(FileTimestamp) == 8);

// This is the game's directory record, not the host's search-result layout.
struct DirectoryEntry {
    unsigned attributes;
    int created;
    int accessed;
    int modified;
    unsigned size;
    char name[260];
};
static_assert(offsetof(DirectoryEntry, name) == 0x14);
static_assert(sizeof(DirectoryEntry) == 0x118);

class DirectorySearch {
public:
    // The caller owns a successful search handle and closes it explicitly.
    // Output is touched only after a successful native search operation.
    static int First(const char* pattern, DirectoryEntry* output);
    static int Next(int handle, DirectoryEntry* output);
    static int Close(int handle);
};

class DirectoryService {
public:
    static int Create(const char* path);
    static int Remove(const char* path);
    static int RemoveFile(const char* path);
};
}  // namespace nfs::file
