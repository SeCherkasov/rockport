#pragma once
#include "core/original.h"
#include "game/frontend/screens/uiwidgetmenu.h"

namespace nfs::frontend {
// The RapSheetMain.fng menu at table89E5C0; distinct from the 0x190 rival screen.
struct __attribute__((may_alias)) RapSheetMainMenuScreen {
    UIWidgetMenu base;
    unsigned pendingPage;
    unsigned selectedPage;
    static RapSheetMainMenuScreen* __attribute__((naked, noipa)) Create(void* setup);
    static RapSheetMainMenuScreen* NFS_THISCALL __attribute__((noipa, force_align_arg_pointer))
        Construct(RapSheetMainMenuScreen* self, void* setup);
    static void NFS_THISCALL __attribute__((noipa, force_align_arg_pointer)) DestroyEntry(RapSheetMainMenuScreen* self);
    static RapSheetMainMenuScreen* NFS_THISCALL __attribute__((naked, noipa)) Delete(RapSheetMainMenuScreen* self, unsigned flags);
    static void NFS_THISCALL __attribute__((naked, noipa)) HandleMessage(RapSheetMainMenuScreen* self, unsigned key, void* record, unsigned, unsigned);
private:
    static void __attribute__((noipa, force_align_arg_pointer)) DispatchMessage(RapSheetMainMenuScreen* self, unsigned key, volatile unsigned* incoming);
    struct Lifetime;
    void ReplayHighlightedButton();
    void OpenPendingPage();
    static RapSheetMainMenuScreen* __attribute__((noipa, force_align_arg_pointer)) CreateBorrowed(void* const volatile& setup);
    static RapSheetMainMenuScreen* __attribute__((noipa, force_align_arg_pointer)) DeleteFromFlags(RapSheetMainMenuScreen* self, const volatile unsigned char& flags);
};
static_assert(sizeof(RapSheetMainMenuScreen) == 0x12c);
static_assert(offsetof(RapSheetMainMenuScreen, pendingPage) == 0x124);
static_assert(offsetof(RapSheetMainMenuScreen, selectedPage) == 0x128);
}  // namespace nfs::frontend
