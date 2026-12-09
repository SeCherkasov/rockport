#pragma once
#include <cstddef>

namespace nfs::file {
struct WholeFileRequest {
    const char* path;
    unsigned unk_04;
    unsigned bytes;
    unsigned unk_0c;
    unsigned flags;
};
struct ArchiveHeaderRequest {
    const char* path;
    unsigned unk_04;
    unsigned flags;
    unsigned mode;
    unsigned unk_10;
};
static_assert(sizeof(WholeFileRequest) == 0x14);
static_assert(offsetof(WholeFileRequest, bytes) == 8);
static_assert(offsetof(WholeFileRequest, flags) == 0x10);
static_assert(sizeof(ArchiveHeaderRequest) == 0x14);

struct WholeFileTransfer {
    const char* path;
    void* buffer;
    unsigned bytes;
    unsigned mode;
    unsigned flags;
};
struct WholeFileBatch {
    int count;
    const char* const* paths;
    int* results;
    int* bytes;
    unsigned flags;
    unsigned mode;
};
static_assert(sizeof(WholeFileTransfer) == 0x14);
static_assert(sizeof(WholeFileBatch) == 0x18);
static_assert(offsetof(WholeFileBatch, flags) == 0x10);

class WholeFile {
public:
    // The returned block belongs to FileAllocator. Reads preserve the device
    // priority decrement used by the synchronous worker entry points.
    static void* Load(int priority, WholeFileRequest& request);
    static void* LoadArchiveDirectory(int priority, const ArchiveHeaderRequest& request);
    static int Size(int priority, const char* path);
    static int Read(int priority, const WholeFileTransfer& request);
    static int Write(int priority, const WholeFileTransfer& request);
    static int LoadMany(WholeFileBatch& request);
    static int SizeOnDevice(const char* path, unsigned mode);
    static void* LoadOnDevice(const char* path, unsigned* bytes, unsigned flags, unsigned mode);
    static void* LoadArchiveOnDevice(const char* path, unsigned flags, unsigned mode);
    static int ReadOnDevice(const char* path, void* destination, unsigned bytes,
                            unsigned flags, unsigned mode);
    static int WriteOnDevice(const char* path, void* buffer, unsigned bytes, unsigned mode);
    static bool LoadManyOnDevice(int count, const char* const* paths, int* results,
                                int* bytes, unsigned flags, unsigned mode);
};
}  // namespace nfs::file
