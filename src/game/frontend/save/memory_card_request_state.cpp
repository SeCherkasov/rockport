#include "core/original_data/shared/online_mixed_operands.h"
#include "game/input/replay/session.h"
#include "game/frontend/save/memory_card_imp.h"
#include "game/frontend/save/memory_card.h"
#include "game/save/storage_interface.h"
#include "game/string/string.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::shape21 {
unsigned NFS_THISCALL cFrontendDatabase_GetUserProfileSaveSize(void*, unsigned char);
}
namespace nfs::frontend {

namespace {
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
}  // namespace

void MemoryCard::ResetOperation(unsigned operation) {
    // Native 518100 captures the operation before any possibly aliased store.
    unsigned heldOperation = operation;
    asm volatile("" : "+r"(heldOperation) : : "memory");
    volatile MemoryCard* const card = this;
    card->field_38 = 0;
    card->field_14 = 0;
    card->field_40 = heldOperation;
    card->field_48 = 0;
}

void MemoryCard::PrepareStorageRequest() {
    volatile MemoryCard* const card = this;
    char* const name = &field_5c;
    const char* const prefix = MemoryCardImp::Prefix(
        static_cast<MemoryCardImp*>(card->field_d0));
    str::Concat(name, prefix, reinterpret_cast<const char*>(NFS_AT(asteriskToken)));

    const unsigned size = shape21::cFrontendDatabase_GetUserProfileSaveSize(
        Global<void*>(NFS_AT(bss_0091CF90)), 0);
    static_cast<MemoryCardImp*>(card->field_d0)->CreateSaveInfo(
        0, NFS_AT(sharedZeroSentinel), size);

    // The device is freshly captured after construction, before header stores.
    void* const device = card->field_d0;
    card->field_00 = name;
    card->field_04 = 1;
    card->field_08 = device;
    card->field_0c = 1;
    ResetOperation(1);

    if (::nfs::replay::PlaybackStateWord() == 0) {
        auto* const storage = static_cast<save::StorageInterface*>(card->field_c8);
        storage->LoadNames(reinterpret_cast<unsigned>(this), 0, nullptr, 0);
    }
}

void MemoryCard::ResetPendingMonitor() {
    MemoryCard* const card = Global<MemoryCard*>(NFS_AT(bss_0091CB20));
    card->ResetOperation(10);
    if (::nfs::replay::PlaybackStateWord() == 0) {
        // Keep the original card across replay detection; only C8 is fresh.
        auto* const storage = static_cast<save::StorageInterface*>(
            static_cast<volatile MemoryCard*>(card)->field_c8);
        storage->SetMonitor(1);
    }
}
}  // namespace nfs::frontend
