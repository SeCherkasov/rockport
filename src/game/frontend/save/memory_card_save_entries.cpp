#include "game/frontend/save/memory_card.h"
#include "core/original.h"
#include "core/hook.h"

namespace nfs::frontend::memory_card_save_entries {
void NFS_THISCALL StartSave(MemoryCard* card) {
    card->StartSave();
}

void NFS_THISCALL StartAutoSave(MemoryCard* card, unsigned forced) {
    card->StartAutoSave(forced);
}
}  // namespace nfs::frontend::memory_card_save_entries

NFS_BIND_CODE(0x00526800, nfs::frontend::memory_card_save_entries::StartSave);
NFS_DIAGNOSTIC_CODE(0x00526800, nfs::frontend::memory_card_save_entries::StartSave);
NFS_BIND_CODE(0x00562ab0, nfs::frontend::memory_card_save_entries::StartAutoSave);
NFS_DIAGNOSTIC_CODE(0x00562ab0, nfs::frontend::memory_card_save_entries::StartAutoSave);
