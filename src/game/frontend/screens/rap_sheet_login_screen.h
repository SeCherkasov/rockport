#pragma once
#include "core/original.h"
#include "game/frontend/screens/base_screen.h"

namespace nfs::frontend {
// RapSheetLogin.fng, table89E5B4; allocation34, with no invented trailing state.
struct __attribute__((may_alias)) RapSheetLoginScreen {
    BaseScreen base;
    unsigned mode;
    char messageFlag;
    unsigned char unk_31[3];
    static RapSheetLoginScreen* __attribute__((naked, noipa)) Create(void* setup);
    static RapSheetLoginScreen* NFS_THISCALL __attribute__((noipa, force_align_arg_pointer))
        Construct(RapSheetLoginScreen* self, void* setup);
    static void NFS_THISCALL __attribute__((noipa, force_align_arg_pointer)) DestroyEntry(RapSheetLoginScreen* self);
    static RapSheetLoginScreen* NFS_THISCALL __attribute__((naked, noipa)) Delete(RapSheetLoginScreen* self, unsigned flags);
    static void NFS_THISCALL __attribute__((naked, noipa)) HandleMessage(RapSheetLoginScreen* self, unsigned key, void* record, unsigned, unsigned);
private:
    static void __attribute__((noipa, force_align_arg_pointer)) DispatchMessage(RapSheetLoginScreen* self, unsigned key, volatile unsigned* incoming);
    struct Lifetime;
    void OpenAfterLogin(volatile unsigned* incoming, bool completed);
    void PublishProfileName();
    static RapSheetLoginScreen* __attribute__((noipa, force_align_arg_pointer)) CreateBorrowed(void* const volatile& setup);
    static RapSheetLoginScreen* __attribute__((noipa, force_align_arg_pointer)) DeleteFromFlags(RapSheetLoginScreen* self, const volatile unsigned char& flags);
};
static_assert(sizeof(RapSheetLoginScreen) == 0x34);
static_assert(offsetof(RapSheetLoginScreen, mode) == 0x2c);
static_assert(offsetof(RapSheetLoginScreen, messageFlag) == 0x30);
}  // namespace nfs::frontend
