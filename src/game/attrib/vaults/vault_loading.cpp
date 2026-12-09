#include "game/attrib/vaults/gameplay_vault.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/race/database/race_database.h"
#include "game/attrib/vaults/gameplay_collections.h"

#include "core/fill.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/images/chunk_image.h"
#include "game/attrib/images/image_cache.h"
#include "game/memory/allocation/attribute_allocators.h"
#include "game/string/string.h"
#include "game/attrib/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib {

namespace {

template<class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

constexpr unsigned kNameSize = 0x80;
const char* const kBinaryFormat = reinterpret_cast<const char*>(NFS_AT(rdata_008A3A58));
const char* const kImageFormat = reinterpret_cast<const char*>(NFS_AT(rdata_008A3A50));
const char* const kResidentLabel = reinterpret_cast<const char*>(NFS_AT(rdata_008A3A98));
const memory::AllocatorVtable* const kCountingVtable =
    reinterpret_cast<const memory::AllocatorVtable*>(NFS_AT(rdata_008A3A24));
const memory::AllocatorVtable* const kLinearVtable =
    reinterpret_cast<const memory::AllocatorVtable*>(NFS_AT(rdata_008A3A24, 0x0c));

unsigned GatherCapacity(GameplayVault* vault) {
    return (GameplayCollections::Measure(&vault->image, &vault->gatherCount) + 0x5fu) & ~15u;
}

}  // namespace

unsigned GameplayVault::LoadResident(void* packedData) {
    auto* const data = static_cast<unsigned char*>(packedData);
    unsigned char* const binaryData = data + dataOffset;
    unsigned char* const imageData = data + imageOffset;
    char binaryName[kNameSize];
    char imageName[kNameSize];
    char label[kNameSize];
    str::Format(binaryName, kBinaryFormat, name);
    str::Format(imageName, kImageFormat, name);
    str::Format(label, kResidentLabel, binaryName);

    void* const copy = memory::HeapAlloc(dataSize, 0);
    // 5f6655 reloads the copy length after allocation, before publishing copy.
    const unsigned copySize = dataSize;
    residentData = copy;
    CopyBlock(copy, binaryData, copySize);
    AttributeBufferCache::Register(binaryName, residentData, dataSize);
    image = ChunkImage::Load(imageName, imageData, imageSize);
    const unsigned bytes = GatherCapacity(this);
    gatherSize = bytes;
    gatherData = memory::HeapAlloc(bytes, 0x400);
    flags |= 1u;
    return flags;
}

void GameplayVault::PreloadTransient(void* packedData, unsigned heapFlags) {
    auto* const data = static_cast<unsigned char*>(packedData);
    unsigned char* const binaryData = data + dataOffset;
    unsigned char* const imageData = data + imageOffset;
    char binaryName[kNameSize];
    char imageName[kNameSize];
    str::Format(binaryName, kBinaryFormat, name);
    str::Format(imageName, kImageFormat, name);

    auto* made = static_cast<memory::CountingAllocator*>(
        memory::PoolAlloc(sizeof(memory::CountingAllocator), nullptr));
    if (made != nullptr) {
        made->alloc_count = 0;
        made->alloc_bytes = 0;
        made->free_count = 0;
        made->free_bytes = 0;
        made->magic = 0xea0ff1ceu;
        made->vtable = kCountingVtable;
        made->heap_flags = heapFlags;
    }
    // Allocation failure still reaches the original dereference after Load.
    made = Opaque(made);
    memory::Allocator* const previous = memory::AttributeAllocation::SetCurrent(made);
    AttributeBufferCache::Register(binaryName, binaryData, dataSize);
    image = ChunkImage::Load(imageName, imageData, imageSize);
    allocator = made;
    allocatorTag = made->magic;
    allocatorBytes = made->alloc_bytes;
    memory::AttributeAllocation::SetCurrent(previous);
    gatherSize = GatherCapacity(this);
}

unsigned GameplayVault::LoadSpans(void* binaryData, void* imageData) {
    char binaryName[kNameSize];
    char imageName[kNameSize];
    str::Format(binaryName, kBinaryFormat, name);
    str::Format(imageName, kImageFormat, name);

    const unsigned end = reinterpret_cast<unsigned>(binaryData) + dataSize;
    gatherData = reinterpret_cast<void*>(end + allocatorBytes);
    dataEnd = reinterpret_cast<unsigned char*>(end);
    auto* const made = static_cast<memory::LinearAllocator*>(
        memory::PoolAlloc(sizeof(memory::LinearAllocator), nullptr));
    if (made != nullptr) {
        unsigned char* const cursor = dataEnd;
        const unsigned tag = allocatorTag;
        const unsigned bytes = allocatorBytes;
        made->cursor = cursor;
        made->magic = 0xea0ff1ceu;
        made->alloc_count = 0;
        made->alloc_bytes = 0;
        made->free_count = 0;
        made->free_bytes = 0;
        made->vtable = kLinearVtable;
        made->remaining = bytes;
        made->unknown_20 = tag;
    }
    memory::Allocator* const previous = memory::AttributeAllocation::SetCurrent(made);
    AttributeBufferCache::Register(binaryName, binaryData, dataSize);
    image = ChunkImage::Load(imageName, imageData, imageSize);
    allocator = made;
    // These originals have no unwind action for the temporary allocator.
    memory::AttributeAllocation::SetCurrent(previous);
    auto* const manager = reinterpret_cast<unsigned char*>(::nfs::attrib::GameplayManager::Current());
    if (manager[0x118] != 0) {
        Activate();
    }
    race::RaceDatabase::LoadVaultAttributes(
        race::RaceDatabase::Current(), reinterpret_cast<unsigned>(this));
    return gatherSize + dataSize + allocatorBytes;
}

}  // namespace nfs::attrib
