#include "game/net/sessions/runtime_storage.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/net/platform/registryruntimeprefix.h"
#include "game/frontend/screens/online_player_options_screen.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/net/sessions/session_settings.h"
#include "game/memory/runtime_memory.h"
#include "game/string/string.h"
#include "core/fill.h"
#include <bit>
#include "core/hook.h"
#include "core/opaque.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {
void* NFS_THISCALL ReadRecord_78cf80(void*, void* record, void* owner);
}
namespace nfs::sweep04 { void* GetSingleton_79a9e0(); }

namespace nfs::frontend {
void* SingletonAt9b4c08();
unsigned BitOfIndex_573020(unsigned index);
namespace {
typedef unsigned Word __attribute__((may_alias));
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
template<class T> volatile T& Field(void* base, unsigned offset) {
    return Global<T>(reinterpret_cast<unsigned>(base) + offset);
}
unsigned char* Bytes(void* base, unsigned offset) {
    return reinterpret_cast<unsigned char*>(reinterpret_cast<unsigned>(base) + offset);
}
}

// These temporaries are records handed to the established providers, not a
// reproduction of the native stack frame or its saved-register homes.
struct OnlinePlayerOptionsScreen::SavedProfileRefresh {
    alignas(4) unsigned char sessionRecord[0x27c];
    alignas(4) unsigned char fetchedRecord[0x280];
    alignas(4) unsigned char profile[0x70];
    alignas(4) unsigned char settings[0x34];

    void SnapshotSession() {
        using Fetch = const void*(void*, void*);
        const void* const record = CodeAt<Fetch>(0x00513bc0u)(
            fetchedRecord, Global<void*>(NFS_AT(bss_0091C398)));
        CopyWords(sessionRecord, record, 0x9f);
    }

    void VisitExistingEntries() {
        using Count = int NFS_THISCALL(void*, int);
        using Entry = void* NFS_THISCALL(void*, int);
        unsigned index = 0;
        while (std::bit_cast<int>(index) < CodeAt<Count>(0x0045d3a0u)(
                   Bytes(sweep04::GetSingleton_79a9e0(), 0x10), 0)) {
            void* const entry = CodeAt<Entry>(0x00790370u)(
                sweep04::GetSingleton_79a9e0(), std::bit_cast<int>(index));
            if (entry == nullptr) break;
            // The comparison's result is unused; the call itself is retained.
            str::Compare(reinterpret_cast<const char*>(Bytes(entry, 0xc)),
                         reinterpret_cast<const char*>(sessionRecord + 0x5c));
            ++index;
        }
    }

    void CreateMissingEntry() {
        using Find = void* NFS_THISCALL(void*, void*, void*);
        void* const owner = Global<void*>(NFS_AT(bss_0091C340));
        void* const existing = CodeAt<Find>(0x007902f0u)(
            sweep04::GetSingleton_79a9e0(),
            reinterpret_cast<void*>(NFS_AT(bss_0091C39C)), owner);
        if (existing != nullptr) return;

        void* const reader = SingletonAt9b4c08();
        // The native immediate is the address of this cell, not its value.
        net::ReadRecord_78cf80(reader, profile,
                             reinterpret_cast<void*>(NFS_AT(bss_0091C340)));
        if (Global<void*>(NFS_AT(bss_0091C358)) == nullptr || Field<unsigned char>(profile, 0x28) == 0)
            return;
        net::SessionSettings::ConstructNamed(settings, 1,
            reinterpret_cast<const char*>(profile + 0x28));
        Field<unsigned char>(settings, 0x30) = 1;
        using Table = void*();
        net::RegistryRuntimePrefix::SendRoomSearch(
            static_cast<net::RegistryRuntimePrefix*>(CodeAt<Table>(0x0079bac0u)()), settings,
                                  nullptr, nullptr);
        PublishSavedPlayerEntry(profile);
        Field<unsigned char>(Global<void*>(NFS_AT(bss_0091CACC)), 0x110) = 1;
    }

    unsigned PublishScreen() {
        void* const database = Global<void*>(NFS_AT(bss_0091CF90));
        const int port = Field<signed char>(database, 0xc);
        const unsigned joyParameter = BitOfIndex_573020(static_cast<unsigned>(port));
        void* const stack = Global<void*>(NFS_AT(publishedFrontendController));
        const unsigned reply = ScreenPackageStack::Push(stack,
            reinterpret_cast<void*>(NFS_AT(rdata_0089E244)), 0, joyParameter, 0);
        Global<Word>(NFS_AT(challengeInvitationPending)) = 0;
        return reply;
    }
};

void OnlinePlayerOptionsScreen::PublishSavedPlayerEntry(const unsigned char* profile) {
    void* const entry = memory::runtime::Allocate(0x114);
    if (entry != nullptr) Field<Word>(entry, 0) = 0;
    Global<void*>(NFS_AT(bss_0091CACC)) = entry;
    // Allocation failure still publishes null and proceeds, as in native.
    str::Copy(reinterpret_cast<char*>(Bytes(entry, 0x2c)),
              reinterpret_cast<const char*>(NFS_AT(bss_0091C39C)));
    str::Copy(reinterpret_cast<char*>(Bytes(
                  Global<void*>(NFS_AT(bss_0091CACC)), 0x4c)),
              reinterpret_cast<const char*>(profile + 0x28));
    str::Copy(reinterpret_cast<char*>(Bytes(
                  Global<void*>(NFS_AT(bss_0091CACC)), 0xec)),
              reinterpret_cast<const char*>(profile + 0x4c));
}

unsigned OnlinePlayerOptionsScreen::RefreshSavedProfile() {
    SavedProfileRefresh refresh;
    refresh.SnapshotSession();
    refresh.VisitExistingEntries();
    refresh.CreateMissingEntry();
    return refresh.PublishScreen();
}
}
NFS_BIND_CODE(0x0053fb30, nfs::frontend::OnlinePlayerOptionsScreen::RefreshSavedProfile);
NFS_DIAGNOSTIC_CODE(0x0053fb30, nfs::frontend::OnlinePlayerOptionsScreen::RefreshSavedProfile);
