#include "game/race/status/race_publication.h"
#include "game/frontend/save/storage_feature_gates.h"
#include "game/input/replay/session.h"
#include "game/frontend/save/memory_card_imp.h"
#include "game/frontend/database/frontend_database.h"
#include "game/frontend/save/memory_card.h"
#include "game/frontend/save/realmciface_memcardinterface.h"
#include "game/save/storage_interface.h"
#include "game/race/parameters/race_parameters.h"
#include "game/string/string.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::shape21 {
unsigned NFS_THISCALL cFrontendDatabase_GetUserProfileSaveSize(void*, unsigned char);
}
namespace nfs::memory {
void* HeapAlloc(unsigned size, unsigned flags);
}
namespace nfs::frontend {
bool VersionMatches_56dc00();

namespace {
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
template<class T> volatile T& At(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base) + offset);
}
volatile MemoryCard* PendingCard() {
    return Global<MemoryCard*>(NFS_AT(bss_0091CB20));
}
}  // namespace

unsigned char MemoryCard::IsSaveAllowed(unsigned char forced) {
    volatile MemoryCard* const card = this;
    if (forced != 0) {
        return 1;
    }
    if (card->field_2b != 0) {
        card->field_2b = 0;
        return 0;
    }
    void* const profile = Global<void*>(NFS_AT(bss_0091CF90));
    const unsigned flags = At<unsigned>(profile, 0x12c);
    if ((flags & 8u) != 0 || (flags & 0x40u) != 0) {
        return 0;
    }
    if (Global<unsigned>(NFS_ADDR(::nfs::frontend::StorageGates().storageEnabled)) == 0 ||
        Global<unsigned>(NFS_ADDR(::nfs::frontend::StorageGates().savingEnabled)) == 0) {
        return 0;
    }
    if (At<unsigned char>(At<void*>(profile, 0x10), 0x38) == 0 &&
        card->field_24 == 0) {
        return 0;
    }
    if (VersionMatches_56dc00()) {
        return 1;
    }
    void* const raceController = Global<void*>(::nfs::race::PublishedRaceStatus::Address());
    if (raceController == nullptr) {
        return 1;
    }
    auto* const parameters = At<race::RaceParameters*>(raceController, 0x1968);
    return parameters == nullptr || parameters->OverrideOpponents() == 0 ? 1 : 0;
}

// The first receiver is held before refresh clears; subsequent callbacks can
// replace the interface, so each remaining update reads C8 again.
void MemoryCard::ClearSaveFlags() {
    volatile MemoryCard* const card = this;
    auto* const storage = static_cast<save::StorageInterface*>(card->field_c8);
    card->field_1a = 0;
    storage->UpdateFlags(0, 2);
    static_cast<save::StorageInterface*>(card->field_c8)->UpdateFlags(0, 4);
    static_cast<save::StorageInterface*>(card->field_c8)->UpdateFlags(0, 0x800);
    static_cast<save::StorageInterface*>(card->field_c8)->UpdateFlags(1, 1);
    static_cast<save::StorageInterface*>(card->field_c8)->UpdateFlags(1, 0x100);
    static_cast<save::StorageInterface*>(card->field_c8)->UpdateFlags(1, 0x200);
    static_cast<save::StorageInterface*>(card->field_c8)->UpdateFlags(1, 0x400);
    static_cast<save::StorageInterface*>(card->field_c8)->UpdateFlags(1, 0x1000);
    static_cast<save::StorageInterface*>(card->field_c8)->UpdateFlags(1, 0x2000);
    static_cast<save::StorageInterface*>(card->field_c8)->UpdateFlags(1, 0x4000);
    static_cast<save::StorageInterface*>(card->field_c8)->UpdateFlags(1, 0x8000);
    static_cast<save::StorageInterface*>(card->field_c8)->UpdateFlags(1, 0x10000);
    static_cast<save::StorageInterface*>(card->field_c8)->UpdateFlags(1, 0x20000);
    static_cast<save::StorageInterface*>(card->field_c8)->UpdateFlags(1, 0x40000);
    static_cast<save::StorageInterface*>(card->field_c8)->UpdateFlags(1, 0x80000);
}

void MemoryCard::Save(const char* name) {
    SaveBorrowed(name);
}

// Native 51890B reads the original name word after the size callback.
void MemoryCard::SaveBorrowed(const char* const volatile& incomingName) {
    const unsigned size = shape21::cFrontendDatabase_GetUserProfileSaveSize(
        Global<void*>(NFS_AT(bss_0091CF90)), 0);
    volatile MemoryCard* const pending = PendingCard();
    const char* const name = incomingName;
    if (pending != nullptr) {
        pending->field_3c = name;
        PendingCard()->field_bc = 0;
        PendingCard()->field_44 = nullptr;
        PendingCard()->field_c0 = size;
    }
    PrepareSaveInfo(name);
    str::WidenCopyN(reinterpret_cast<short*>(NFS_AT(bss_0091C2B8)), name, 0x10);
    SerializeSaveBuffer();
    SubmitSaveRequest();
}

void MemoryCard::PrepareSaveInfo(const char* name) {
    volatile MemoryCard* const card = this;
    void* const device = card->field_d0;
    if (At<void*>(device, 8) == nullptr) {
        static_cast<MemoryCardImp*>(device)->CreateSaveInfo(
            0, reinterpret_cast<unsigned>(name), card->field_c0);
        const char* const prefix = MemoryCardImp::Prefix(
            static_cast<MemoryCardImp*>(card->field_d0));
        str::Concat(&field_5c, prefix, name);
    }
}

void MemoryCard::SerializeSaveBuffer() {
    volatile MemoryCard* const card = this;
    void* const block = memory::HeapAlloc(card->field_c0, 0x40);
    const unsigned size = card->field_c0;
    card->field_44 = block;
    Global<cFrontendDatabase*>(NFS_AT(bss_0091CF90))->WriteProfileImage(block, size);
    const unsigned serializedSize = card->field_c0;
    card->field_54 = 0x10d;
    card->field_58 = static_cast<int>(serializedSize);
    card->field_38 = 0;
    card->field_14 = 0;
    card->field_40 = 3;
    card->field_48 = 0;
}

void MemoryCard::SubmitSaveRequest() {
    if (::nfs::replay::PlaybackStateWord() != 0) {
        return;
    }
    volatile MemoryCard* const card = this;
    void* const stream = At<void*>(card->field_d0, 8);
    void* const block = card->field_44;
    void* const storage = card->field_c8;
    static_cast<RealmcIface_MemcardInterface*>(storage)->Save(
        &field_5c, &field_54, block, stream, 0);
}
}  // namespace nfs::frontend
