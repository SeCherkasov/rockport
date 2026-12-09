#pragma once

#include <cstddef>

namespace nfs::memory { struct Allocator; }

namespace nfs::attrib {

struct ChunkImage;
struct GameplayVaultRuntime;

// Serialized 0x40-byte vault record with runtime ownership filled by loading.
class __attribute__((may_alias)) GameplayVault {
public:
    unsigned LoadResident(void* packedData);
    void PreloadTransient(void* packedData, unsigned heapFlags);
    unsigned LoadSpans(void* binaryData, void* imageData);
    void Activate();
    void Deactivate();
    void Unload();
    void UnloadIfLoaded();

    ChunkImage* image;
    const char* name;
    unsigned flags;
    void* residentData;
    unsigned dataOffset;
    unsigned dataSize;
    unsigned imageOffset;
    unsigned imageSize;
    memory::Allocator* allocator;
    unsigned allocatorBytes;
    unsigned allocatorTag;
    unsigned char* dataEnd;
    unsigned gatherSize;
    unsigned gatherCount;
    GameplayVaultRuntime* activationState;
    void* gatherData;
};
static_assert(sizeof(GameplayVault) == 0x40);
static_assert(offsetof(GameplayVault, image) == 0x00);
static_assert(offsetof(GameplayVault, name) == 0x04);
static_assert(offsetof(GameplayVault, flags) == 0x08);
static_assert(offsetof(GameplayVault, residentData) == 0x0c);
static_assert(offsetof(GameplayVault, dataOffset) == 0x10);
static_assert(offsetof(GameplayVault, dataSize) == 0x14);
static_assert(offsetof(GameplayVault, imageOffset) == 0x18);
static_assert(offsetof(GameplayVault, imageSize) == 0x1c);
static_assert(offsetof(GameplayVault, allocator) == 0x20);
static_assert(offsetof(GameplayVault, allocatorBytes) == 0x24);
static_assert(offsetof(GameplayVault, allocatorTag) == 0x28);
static_assert(offsetof(GameplayVault, dataEnd) == 0x2c);
static_assert(offsetof(GameplayVault, gatherSize) == 0x30);
static_assert(offsetof(GameplayVault, gatherCount) == 0x34);
static_assert(offsetof(GameplayVault, activationState) == 0x38);
static_assert(offsetof(GameplayVault, gatherData) == 0x3c);

}  // namespace nfs::attrib
