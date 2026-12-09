#include "game/frontend/screens/main_menu_transition.h"
#include "game/attrib/profiles/user_profile.h"
#include "game/frontend/save/memory_card.h"
#include "game/frontend/manager/manager.h"
#include "game/save/storage_interface.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {

namespace {
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}

template<class T> volatile T& At(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base) + offset);
}
}  // namespace

// Native 526800: normal save clears the driver flags. Band B0 instead
// configures the current storage object twice, reloading it after callback.
void MemoryCard::StartSave() {
    volatile MemoryCard* const card = this;
    card->field_20 = 0;
    if ((Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().flags)) & 0xf0u) == 0xb0u) {
        auto* const storage = static_cast<save::StorageInterface*>(card->field_c8);
        card->field_1a = 1;
        storage->UpdateFlags(0, 0xffffffffu);
        auto* const currentStorage = static_cast<save::StorageInterface*>(card->field_c8);
        currentStorage->UpdateFlags(1, 0x100);
    } else {
        ClearSaveFlags();
    }

    void* const profile = Global<void*>(NFS_AT(bss_0091CF90));
    void* const record = At<void*>(profile, 0x10);
    const char* const name = attrib::UserProfile::Name(
        reinterpret_cast<const attrib::UserProfile*>(record));
    Save(name);
}

// Native 562AB0: eligibility is only AL. Profile and controller state are
// read after that call; the error byte remains fresh after the icon callback.
void MemoryCard::StartAutoSave(unsigned forced) {
    if (IsSaveAllowed(static_cast<unsigned char>(forced)) == 0) {
        return;
    }
    if (At<unsigned char>(Global<void*>(NFS_AT(bss_0091CF90)), 3) == 0) {
        return;
    }
    if ((Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().flags)) & 0xf0u) != 0xb0u) {
        ShowAutoSaveIcon();
        Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().flags)) = 0;
    }

    volatile MemoryCard* const card = this;
    if (card->field_24 != 0) {
        HandleAutoSaveFailure();
        return;
    }
    card->field_1e = 1;
    card->field_20 = 1;
    FEManager::Current()->controllerPromptsBlocked = 1;
    StartSave();
}
}  // namespace nfs::frontend
