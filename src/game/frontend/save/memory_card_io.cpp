#include "core/original_data/shared/online_mixed_operands.h"
#include "game/frontend/screens/main_menu_transition.h"
#include "game/attrib/profiles/user_profile.h"
#include "game/input/replay/session.h"
#include "game/frontend/database/frontend_database.h"
#include "game/frontend/save/memory_card_imp.h"
#include "game/frontend/save/memory_card.h"
#include "game/frontend/save/realmciface_memcardinterface.h"
#include "game/save/storage_interface.h"
#include "game/string/string.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::shape21 {
unsigned NFS_THISCALL cFrontendDatabase_GetUserProfileSaveSize(void*, unsigned char);
}
namespace nfs::input {
unsigned GetData_660100(unsigned, unsigned);
}
namespace nfs::memory {
void* HeapAlloc(unsigned size, unsigned flags);
}
namespace nfs::frontend {
void IJoyHelper_EmulateMemoryCardLibrary(int);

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
short* SharedTitle() {
    return reinterpret_cast<short*>(NFS_AT(bss_0091C2B8));
}
const char* Prefix(void* device) {
    return MemoryCardImp::Prefix(static_cast<MemoryCardImp*>(device));
}
}  // namespace

void MemoryCard::Load(const char* name) {
    LoadBorrowed(name);
}

void MemoryCard::LoadBorrowed(const char* const volatile& incomingName) {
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
    cFrontendDatabase::CreateProfileBackup(
        static_cast<cFrontendDatabase*>(Global<void*>(NFS_AT(bss_0091CF90))), 1);
    volatile MemoryCard* const card = this;
    void* const block = memory::HeapAlloc(card->field_c0, 0x40);
    card->field_44 = block;
    if (name != nullptr) {
        str::WidenCopyN(SharedTitle(), name, 0x10);
        const char* const prefix = Prefix(card->field_d0);
        str::Concat(&field_5c, prefix, name);
    }
    ResetOperation(5);
    if (::nfs::replay::PlaybackStateWord() == 0) {
        void* const storage = card->field_c8;
        static_cast<RealmcIface_MemcardInterface*>(storage)->Open(
            &field_5c, 0, 0, SharedTitle(), nullptr);
    }
}

void MemoryCard::Delete(const char* name) {
    volatile MemoryCard* const card = this;
    ResetOperation(6);
    if (name != nullptr) {
        str::WidenCopyN(SharedTitle(), name, 0x10);
        const char* const prefix = Prefix(card->field_d0);
        str::Concat(&field_5c, prefix, name);
    }
    if (::nfs::replay::PlaybackStateWord() == 0) {
        auto* const storage = static_cast<save::StorageInterface*>(card->field_c8);
        storage->DeleteName(&field_5c, reinterpret_cast<int>(SharedTitle()));
    }
}

void MemoryCard::List(const char* name, void* entries) {
    volatile MemoryCard* const pending = PendingCard();
    if (pending != nullptr) {
        pending->field_3c = nullptr;
        PendingCard()->field_bc = 0;
        PendingCard()->field_44 = nullptr;
        PendingCard()->field_c0 = 0;
    }
    volatile MemoryCard* const card = this;
    void* const device = card->field_d0;
    card->field_4c = 0;
    const char* const prefix = Prefix(device);
    str::Concat(&field_5c, prefix, reinterpret_cast<const char*>(NFS_AT(asteriskToken)));
    ResetOperation(7);
    if (::nfs::replay::PlaybackStateWord() == 0) {
        const char* const selectedName = name == nullptr ? &field_5c : name;
        static_cast<save::StorageInterface*>(card->field_c8)->FindEntries(selectedName, entries);
        return;
    }
    IJoyHelper_EmulateMemoryCardLibrary(__builtin_bit_cast(int, input::GetData_660100(8, 9)));
}

void MemoryCard::BeginRun(unsigned char changeMode) {
    BeginRunBorrowed(changeMode);
}

void MemoryCard::BeginRunBorrowed(const volatile unsigned char& incomingChangeMode) {
    char text[0x10];
    void* const profile = Global<void*>(NFS_AT(bss_0091CF90));
    str::Copy(text, attrib::UserProfile::Name(
        reinterpret_cast<const attrib::UserProfile*>(At<void*>(profile, 0x10))));
    const unsigned size = shape21::cFrontendDatabase_GetUserProfileSaveSize(
        Global<void*>(NFS_AT(bss_0091CF90)), 0);
    volatile MemoryCard* const pending = PendingCard();
    if (pending != nullptr) {
        pending->field_3c = text;
        PendingCard()->field_bc = 0;
        PendingCard()->field_44 = nullptr;
        PendingCard()->field_c0 = size;
    }
    volatile MemoryCard* const card = this;
    const char* const prefix = Prefix(card->field_d0);
    str::Concat(&field_5c, prefix, text);
    str::WidenCopyN(SharedTitle(), text, 0x10);
    if (card->field_cc != nullptr &&
        (Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().flags)) & 0xf0u) == 0xa0u) {
        card->field_1a = 1;
        static_cast<save::StorageInterface*>(card->field_c8)->UpdateFlags(0, 0xffffffffu);
    } else {
        card->field_1a = 0;
        static_cast<save::StorageInterface*>(card->field_c8)->UpdateFlags(1, 0xffffffffu);
    }
    static_cast<save::StorageInterface*>(card->field_c8)->UpdateFlags(0, 1);
    // Native 526986 first reads the incoming BYTE after both flag callbacks.
    const unsigned char changeMode = incomingChangeMode;
    if (changeMode != 0) {
        const unsigned bits = Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().flags));
        Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().previousMode)) = bits & 0xf0u;
        Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().flags)) = (bits & 0xffffffafu) | 0xa0u;
    } else {
        card->field_27 = 1;
    }
    ResetOperation(4);
    if (::nfs::replay::PlaybackStateWord() == 0) {
        auto* const storage = static_cast<save::StorageInterface*>(card->field_c8);
        storage->PostAutosave(changeMode != 0 ? 1u : 0u, 0, 0,
                              reinterpret_cast<unsigned>(text), 0xffffffffu);
    }
    if (changeMode == 0 && ::nfs::replay::PlaybackStateWord() != 0) {
        IJoyHelper_EmulateMemoryCardLibrary(
            __builtin_bit_cast(int, input::GetData_660100(8, 9)));
    }
}

void MemoryCard::ProcessQueuedOperation() {
    volatile MemoryCard* const card = this;
    if (card->field_cc != nullptr) {
        switch (card->field_38) {
        case 5:
            Load(card->field_3c);
            break;
        case 6:
            Delete(card->field_3c);
            break;
        case 7:
            List(nullptr, nullptr);
            break;
        default:
            break;
        }
    }
    card->field_38 = 0;
}
}  // namespace nfs::frontend
