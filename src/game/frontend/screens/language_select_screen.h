#pragma once

#include "game/frontend/screens/icon_scroller_menu.h"

namespace nfs::frontend {

// LanguageSelectScreen: factory tag8A276C, LS_LangSelect registry, ctor5A34E0.
// The existing menu prefix ends at148; the constructor publishes one final word.
struct __attribute__((may_alias)) LanguageSelectScreen {
    IconScrollerMenu menu;
    unsigned field_148;

    LanguageSelectScreen* Initialize(void* setup);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        Destroy(LanguageSelectScreen* screen);
    static LanguageSelectScreen* NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        Delete(LanguageSelectScreen* screen, unsigned flags);
    static __attribute__((noipa, force_align_arg_pointer,
                          optimize("no-optimize-sibling-calls")))
    LanguageSelectScreen* NFS_THISCALL ConstructStorage(LanguageSelectScreen* self, void* setup);
    static __attribute__((noipa, force_align_arg_pointer,
                          optimize("no-optimize-sibling-calls")))
    LanguageSelectScreen* Create(void* setup);

private:
    static LanguageSelectScreen* __attribute__((noipa, force_align_arg_pointer))
        DeleteBorrowed(LanguageSelectScreen* screen, const volatile unsigned char* flags);

    struct Creation;
    static LanguageSelectScreen* CreateBorrowed(void* const volatile* originalSetup);
};

static_assert(offsetof(LanguageSelectScreen, menu) == 0);
static_assert(offsetof(LanguageSelectScreen, field_148) == 0x148);
static_assert(sizeof(LanguageSelectScreen) == 0x14c);

}  // namespace nfs::frontend
