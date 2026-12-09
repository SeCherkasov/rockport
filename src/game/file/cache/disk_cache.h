#pragma once

#include <cstddef>

namespace nfs::file {
struct FileHandleRecord;
struct DiskCacheEntry {
    char name[0x104];
    unsigned char held;
};
static_assert(sizeof(DiskCacheEntry) == 0x105);
static_assert(offsetof(DiskCacheEntry, held) == 0x104);

// Persisted metadata: entries follow this prefix with a byte stride of 0x105.
struct DiskCacheHeader {
    unsigned headerSize;
    int version;
    int checksum;
    unsigned entryCount;
    unsigned totalLow;
    unsigned totalHigh;
    unsigned resumePosition;
    char resumeName[0x104];
    unsigned short resumeChecksum;
    unsigned char unk_122[6];

    DiskCacheEntry* Entries() {
        return reinterpret_cast<DiskCacheEntry*>(
            reinterpret_cast<unsigned char*>(this) + sizeof(DiskCacheHeader));
    }
};
static_assert(sizeof(DiskCacheHeader) == 0x128);
static_assert(offsetof(DiskCacheHeader, totalLow) == 0x10);
static_assert(offsetof(DiskCacheHeader, resumePosition) == 0x18);
static_assert(offsetof(DiskCacheHeader, resumeName) == 0x1c);
static_assert(offsetof(DiskCacheHeader, resumeChecksum) == 0x120);

class DiskFileCache {
public:
    static DiskCacheHeader* Current();
    static unsigned char Contains(const char* name);
    static DiskCacheEntry* Find(const char* name, DiskCacheHeader* header);
    static DiskCacheEntry* Insert(const char* name);
    static bool Copy(const char* name, unsigned tag);
    static unsigned CopyToNativeFile(FileHandleRecord* source, void* destination,
                                     unsigned priority, unsigned short* checksum);
    static bool Store(const char* name, const void* data, int size, unsigned tag);
    static void Flush();
    static int CompareNames(const char* left, const char* right);

private:
    static long long FreeSpace(const char* path);
};
}  // namespace nfs::file
