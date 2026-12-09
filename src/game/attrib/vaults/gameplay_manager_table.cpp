#include "game/attrib/vaults/gameplay_manager.h"
#include "game/attrib/vaults/gameplay_vault.h"

#include "core/fill.h"
#include "game/memory/heap/general_heap.h"
#include "game/memory/runtime_memory.h"
#include "game/string/string.h"

#include <new>

namespace nfs::attrib {

void GameplayManager::BuildVaultTable(const VaultStreamHeader* source) {
    void* const names = memory::runtime::Allocate(source->namesBytes);
    field_28 = static_cast<unsigned char*>(names);
    // The source fields are loaded after allocation and the names publication.
    CopyBlock(names, reinterpret_cast<const unsigned char*>(source) + source->namesOffset,
              source->namesBytes);

    const unsigned count = source->count;
    field_20 = count;
    field_24 = static_cast<unsigned char*>(memory::GeneralHeap::Allocate(count << 6, 0x1000));
    if (VaultCount() == 0) {
        return;
    }
    unsigned index = 0;
    unsigned offset = 0;
    const auto* entry = reinterpret_cast<const VaultDescription*>(source + 1);
    do {
        const char* const name = reinterpret_cast<const char*>(
            reinterpret_cast<unsigned>(VaultNames()) + entry->nameOffset);
        GameplayVault* const storage = VaultAtOffset(offset);
        if (storage != nullptr) {
            // Default initialization starts the record lifetime without zeroing it.
            auto* const record = ::new (storage) GameplayVault;
            record->name = name;
            record->image = nullptr;
            record->flags = 0;
            record->residentData = nullptr;
            record->dataOffset = entry->dataOffset;
            record->dataSize = (entry->dataBytes + 15u) & ~15u;
            record->imageOffset = entry->imageOffset;
            record->imageSize = (entry->imageBytes + 15u) & ~15u;
            record->allocator = nullptr;
            record->allocatorBytes = 0;
            record->allocatorTag = 0;
            record->dataEnd = nullptr;
            record->gatherSize = 0;
            record->gatherCount = 0;
            record->activationState = nullptr;
            record->gatherData = nullptr;
        }
        ++index;
        ++entry;
        offset += 0x40u;
    } while (index < VaultCount());
}

GameplayVault* GameplayManager::FindVault(const char* name) {
    int low = 0;
    int high = static_cast<int>(VaultCount() - 1u);
    while (low <= high) {
        const int middle = static_cast<int>(static_cast<unsigned>(high) +
                                            static_cast<unsigned>(low)) >> 1;
        const unsigned offset = static_cast<unsigned>(middle) << 6;
        const int order = str::Compare(name, VaultAtOffset(offset)->name);
        if (order > 0) {
            low = middle + 1;
        } else if (order == 0) {
            return VaultAtOffset(offset);
        } else {
            high = middle - 1;
        }
    }
    return nullptr;
}

}  // namespace nfs::attrib
