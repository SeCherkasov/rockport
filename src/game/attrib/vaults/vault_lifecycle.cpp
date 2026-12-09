#include "game/attrib/vaults/gameplay_vault.h"
#include "game/race/database/race_database.h"

#include "core/original.h"
#include "game/attrib/images/chunk_image.h"
#include "game/attrib/images/image_cache.h"
#include "game/memory/legacy/memory.h"
#include "game/memory/runtime_memory.h"
#include "game/string/string.h"
#include "game/attrib/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib {
namespace {

template<class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

using DeleteAllocator = void NFS_THISCALL(memory::Allocator* self, unsigned flags);

void DeleteAllocatorOwner(memory::Allocator* owner) {
    auto* const table = reinterpret_cast<DeleteAllocator* const*>(owner->vtable);
    table[2](owner, 1u);
}

}  // namespace

void GameplayVault::Unload() {
    char binaryName[0x80];
    char imageName[0x80];

    race::RaceDatabase::ReleaseVaultAttributes(
        race::RaceDatabase::Current(), reinterpret_cast<unsigned>(this));

    memory::Allocator* displaced = nullptr;
    if ((flags & 1u) == 0) {
        displaced = memory::AttributeAllocation::SetCurrent(allocator);
    }
    if (activationState != nullptr) {
        Deactivate();
    }
    if ((flags & 1u) != 0) {
        memory::HeapFree(gatherData);
    }

    ChunkImage* const unloading = image;
    gatherData = nullptr;
    unloading->Unload();
    // Unload callbacks may replace the image held by the vault.
    image->ReleaseReference();

    const char* const binaryBaseName = name;
    image = nullptr;
    str::Format(binaryName, reinterpret_cast<const char*>(NFS_AT(rdata_008A3A58)),
                binaryBaseName);
    AttributeBufferCache::Unregister(binaryName);
    str::Format(imageName, reinterpret_cast<const char*>(NFS_AT(rdata_008A3A50)), name);
    AttributeImageCache::Unregister(imageName);

    if (displaced != nullptr) {
        memory::AttributeAllocation::SetCurrent(displaced);
    }
    if ((flags & 1u) == 0) {
        memory::Allocator* const owner = allocator;
        if (owner != nullptr) {
            DeleteAllocatorOwner(owner);
        }
        allocator = nullptr;
    }
    if ((flags & 1u) != 0) {
        // 652b10 -> 7c7250 -> Free_7c7290; its physical reply is unused here.
        memory::runtime::Release(residentData);
        const unsigned remainingFlags = flags;
        residentData = nullptr;
        flags = remainingFlags & ~1u;
    }
}

void GameplayVault::UnloadIfLoaded() {
    if (image != nullptr) {
        Unload();
    }
}

}  // namespace nfs::attrib
