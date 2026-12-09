#include "game/runtime/message_dialog.h"
#include "platform/imports.h"
#include "core/original.h"
#include "game/runtime/original_data/objects.h"
#include <cstddef>

namespace nfs::runtime {
namespace {

using Display = int NFS_STDCALL(void*, const char*, const char*, unsigned);
using ActiveWindow = void* NFS_STDCALL();
using ActivePopup = void* NFS_STDCALL(void*);
using CurrentStation = void* NFS_STDCALL();
using StationInformation = int NFS_STDCALL(void*, int, void*, unsigned, unsigned*);

struct StationFlags {
    int inherit;
    int reserved;
    unsigned flags;
};
static_assert(sizeof(StationFlags) == 12);
static_assert(offsetof(StationFlags, flags) == 8);

// These cached pointers are separate words in the data image, not a struct.
Display* volatile& DisplaySlot() {
    return *reinterpret_cast<Display* volatile*>(NFS_AT(bss_009BAEDC));
}
ActiveWindow* volatile& ActiveWindowSlot() {
    return *reinterpret_cast<ActiveWindow* volatile*>(NFS_AT(bss_009BAEE0));
}
ActivePopup* volatile& ActivePopupSlot() {
    return *reinterpret_cast<ActivePopup* volatile*>(NFS_AT(bss_009BAEE4));
}
CurrentStation* volatile& CurrentStationSlot() {
    return *reinterpret_cast<CurrentStation* volatile*>(NFS_AT(bss_009BAEE8));
}
StationInformation* volatile& StationInformationSlot() {
    return *reinterpret_cast<StationInformation* volatile*>(NFS_AT(bss_009BAEEC));
}

unsigned SystemFamily() {
    return *reinterpret_cast<const volatile unsigned*>(NFS_AT(bss_009BAA20));
}
unsigned SystemMajorVersion() {
    return *reinterpret_cast<const volatile unsigned*>(NFS_AT(bss_009BAA2C));
}

void* LoadDialogLibrary() {
    using Load = void* NFS_STDCALL(const char*);
    Load* const load = *reinterpret_cast<Load* const volatile*>(
        NFS_IMPORT_AT(LoadLibraryA));
    return load(reinterpret_cast<const char*>(NFS_AT(rdata_008BCDB0)));
}

void* FindDialogProcedure(void* library, const char* name) {
    using Find = void* NFS_STDCALL(void*, const char*);
    Find* const find = *reinterpret_cast<Find* const volatile*>(
        NFS_IMPORT_AT(GetProcAddress));
    return find(library, name);
}

bool EnsureDialogAvailable() {
    if (DisplaySlot() != nullptr) {
        return true;
    }
    void* const library = LoadDialogLibrary();
    if (library == nullptr) {
        return false;
    }
    DisplaySlot() = reinterpret_cast<Display*>(FindDialogProcedure(
        library, reinterpret_cast<const char*>(NFS_AT(rdata_008BD8D4))));
    if (DisplaySlot() == nullptr) {
        return false;
    }
    ActiveWindowSlot() = reinterpret_cast<ActiveWindow*>(FindDialogProcedure(
        library, reinterpret_cast<const char*>(NFS_AT(rdata_008BD8C4))));
    ActivePopupSlot() = reinterpret_cast<ActivePopup*>(FindDialogProcedure(
        library, reinterpret_cast<const char*>(NFS_AT(rdata_008BD8B0))));
    if (SystemFamily() == 2) {
        StationInformationSlot() = reinterpret_cast<StationInformation*>(
            FindDialogProcedure(library,
                reinterpret_cast<const char*>(NFS_AT(rdata_008BD894))));
        if (StationInformationSlot() != nullptr) {
            CurrentStationSlot() = reinterpret_cast<CurrentStation*>(
                FindDialogProcedure(library,
                    reinterpret_cast<const char*>(NFS_AT(rdata_008BD87C))));
        }
    }
    return true;
}

bool IsUnattendedStation() {
    if (CurrentStationSlot() == nullptr) {
        return false;
    }
    void* const station = CurrentStationSlot()();
    if (station == nullptr) {
        return true;
    }
    StationFlags flags;
    unsigned written;
    // The accepted success contract writes the twelve-byte flags output.
    if (StationInformationSlot()(station, 1, &flags, sizeof(flags), &written) == 0) {
        return true;
    }
    return (flags.flags & 1) == 0;
}

void* SelectDialogOwner() {
    void* owner = nullptr;
    if (ActiveWindowSlot() != nullptr) {
        owner = ActiveWindowSlot()();
    }
    if (owner != nullptr && ActivePopupSlot() != nullptr) {
        owner = ActivePopupSlot()(owner);
    }
    return owner;
}

}  // namespace

__attribute__((noipa)) int RuntimeMessageDialog::ShowIncoming(
    volatile unsigned* incoming) {
    if (!EnsureDialogAvailable()) {
        return 0;
    }
    void* owner = nullptr;
    if (IsUnattendedStation()) {
        // This publication changes the native original third argument cell.
        incoming[2] |= SystemMajorVersion() >= 4 ? 0x200000u : 0x40000u;
    } else {
        owner = SelectDialogOwner();
    }
    const unsigned kind = incoming[2];
    const char* const caption = reinterpret_cast<const char*>(incoming[1]);
    const char* const text = reinterpret_cast<const char*>(incoming[0]);
    return DisplaySlot()(owner, text, caption, kind);
}

}  // namespace nfs::runtime
