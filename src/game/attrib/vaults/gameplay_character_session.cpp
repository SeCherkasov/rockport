#include "game/attrib/vaults/gameplay_manager.h"
#include "game/race/characters/gameplay_character.h"

#include "core/original.h"
#include "game/memory/byte_memory.h"
#include "game/memory/pools/fast_memory.h"

namespace nfs::attrib {
namespace {

unsigned PointerStorageBytes(void** first, void** last) {
    // Native SUB/SAR2/SHL2: unsigned address subtraction with low bits dropped.
    return (reinterpret_cast<unsigned>(last) - reinterpret_cast<unsigned>(first)) & ~3u;
}

}  // namespace

void GameplayManager::AddPendingCharacter(void* character) {
    void** cursor = field_80;
    void** const end = field_84;
    while (cursor != end && *cursor != character) {
        ++cursor;
    }
    if (cursor == end) {
        using Append = void NFS_THISCALL(void*, void**);
        // The remaining vector-storage entry takes the address of the value.
        CodeAt<Append>(0x005f3480u)(&vectorAllocator, &character);
    }
}

void GameplayManager::RemovePendingCharacter(void* character) {
    void** cursor = field_80;
    void** const end = field_84;
    while (cursor != end && *cursor != character) {
        ++cursor;
    }
    if (cursor != end) {
        void** const next = cursor + 1;
        const unsigned bytes = PointerStorageBytes(next, field_84);
        memory::Copy(cursor, next, bytes);
        field_84 = reinterpret_cast<void**>(reinterpret_cast<unsigned>(field_84) - 4u);
    }
}

void GameplayManager::ServicePendingCharacters() {
    for (void** cursor = field_80; cursor != field_84; ++cursor) {
        auto* const character = static_cast<race::GameplayCharacter*>(*cursor);
        const unsigned char state = character->state;
        if ((state == 2 || state == 3) && character->AdvanceSpawn()) {
            return;
        }
    }
}

void GameplayManager::UnspawnUselessCharacters() {
    for (void** cursor = field_80; cursor != field_84; ++cursor) {
        auto* const character = static_cast<race::GameplayCharacter*>(*cursor);
        if (character->IsNoLongerUseful()) {
            character->Unspawn();
            return;
        }
    }
}

void GameplayManager::UnspawnAllCharacters() {
    for (;;) {
        void** const first = field_80;
        // SAR2/TEST in the original also rejects an unaligned 1..3-byte span.
        if (first == nullptr || PointerStorageBytes(first, field_84) == 0) {
            break;
        }
        auto* const character = static_cast<race::GameplayCharacter*>(*first);
        character->Unspawn();
        // A binding callback can remove or replace the first slot and the list.
    }

    void** const storage = field_80;
    if (storage != nullptr) {
        const unsigned bytes = PointerStorageBytes(storage, field_88);
        memory::FastMem::Global().Free(storage, bytes, nullptr);
    }
    field_80 = nullptr;
    field_84 = nullptr;
    field_88 = nullptr;
}

}  // namespace nfs::attrib
