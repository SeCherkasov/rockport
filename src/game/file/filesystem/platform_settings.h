#pragma once

#include <cstddef>

namespace nfs::file {

// Byte record accepted by the file library settings entries. The same record
// is read by the allocator, filesystem, async transfers and disk cache.
struct PlatformFileSettings {
    unsigned bytes;
    void* allocator;
    int handleCount;
    int operationCount;
    int searchPathCount;
    unsigned searchPathBytes;
    int deviceCount;
    unsigned deviceThreadStackSize;
    unsigned unk_20[2];
    unsigned transferChunkBytes;
    unsigned allocationNoteValue;
    const char* cacheDirectory;
    const char* sourceDirectory;
    unsigned maximumCacheBytesLow;
    int maximumCacheBytesHigh;
    unsigned minimumFreeBytesLow;
    int minimumFreeBytesHigh;
    unsigned unk_48[2];
};

static_assert(sizeof(PlatformFileSettings) == 0x50);
static_assert(alignof(PlatformFileSettings) == 4);
static_assert(offsetof(PlatformFileSettings, allocator) == 0x04);
static_assert(offsetof(PlatformFileSettings, handleCount) == 0x08);
static_assert(offsetof(PlatformFileSettings, operationCount) == 0x0c);
static_assert(offsetof(PlatformFileSettings, searchPathCount) == 0x10);
static_assert(offsetof(PlatformFileSettings, searchPathBytes) == 0x14);
static_assert(offsetof(PlatformFileSettings, deviceCount) == 0x18);
static_assert(offsetof(PlatformFileSettings, deviceThreadStackSize) == 0x1c);
static_assert(offsetof(PlatformFileSettings, transferChunkBytes) == 0x28);
static_assert(offsetof(PlatformFileSettings, allocationNoteValue) == 0x2c);
static_assert(offsetof(PlatformFileSettings, cacheDirectory) == 0x30);
static_assert(offsetof(PlatformFileSettings, sourceDirectory) == 0x34);
static_assert(offsetof(PlatformFileSettings, maximumCacheBytesLow) == 0x38);
static_assert(offsetof(PlatformFileSettings, maximumCacheBytesHigh) == 0x3c);
static_assert(offsetof(PlatformFileSettings, minimumFreeBytesLow) == 0x40);
static_assert(offsetof(PlatformFileSettings, minimumFreeBytesHigh) == 0x44);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern PlatformFileSettings gPlatformFileSettings;
#endif

inline PlatformFileSettings& FileSettings() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return gPlatformFileSettings;
#else
    return *reinterpret_cast<PlatformFileSettings*>(0x009076d8u);
#endif
}

}  // namespace nfs::file
