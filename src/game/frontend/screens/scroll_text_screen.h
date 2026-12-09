#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/frontend/screens/base_screen.h"
#include "game/frontend/widgets/fe_scroll_bar.h"
#include "game/frontend/widgets/text_scroller.h"

namespace nfs::frontend {

// Complete screen storage, as allocated by the 0x78e380 factory.
struct __attribute__((may_alias)) ScrollTextScreen {
    BaseScreen base;
    unsigned char unk_2c[0x18];
    unsigned char buttonCount;
    unsigned char unk_45[3];
    FEScrollBar scrollBar;
    TextScroller text;

    static ScrollTextScreen* __attribute__((naked, noipa)) NFS_THISCALL Initialize(
        void* storage, void* setup);
    static void NFS_THISCALL Notify(ScrollTextScreen* self, unsigned message,
                                    void* payload, unsigned third, unsigned fourth);
    static void NFS_THISCALL Destroy(ScrollTextScreen* self);
    static ScrollTextScreen* __attribute__((naked, noipa)) Create(void* setup);
    // Consumes the one-shot +177 request, then tail-forwards original setup S4
    // to this factory or the accepted ScrollTextScreen2 factory (570A60).
    static void* __attribute__((naked, noipa)) CreateSelected(void* setup);
    static ScrollTextScreen* __attribute__((naked, noipa)) NFS_THISCALL Delete(
        ScrollTextScreen* self, unsigned flags);

private:
    static bool __attribute__((noipa)) ConsumeCreationRequest();
    struct Lifetime;
    struct Creation;
    static ScrollTextScreen* InitializeArguments(ScrollTextScreen*, volatile unsigned* setup);
    static void ConstructStorage(void* payload);
    static void ReleaseConstruction(void* payload);
    static void DestroyTextForUnwind(void* payload);
    static void ReleaseExceptionalBase(void* payload);
    static void DestroyStorage(void* payload);
    static ScrollTextScreen* CreateArguments(volatile unsigned* setup);
    static void CreateStorage(void* payload);
    static void ReleaseCreation(void* payload);
    static ScrollTextScreen* DeleteArguments(ScrollTextScreen*, volatile unsigned* flags);
    static void __attribute__((naked, noipa)) CleanupAllocation(void*, unsigned, unsigned);
};

static_assert(offsetof(ScrollTextScreen, base) == 0);
static_assert(offsetof(ScrollTextScreen, buttonCount) == 0x44);
static_assert(offsetof(ScrollTextScreen, scrollBar) == 0x48);
static_assert(offsetof(ScrollTextScreen, text) == 0xa4);
static_assert(offsetof(ScrollTextScreen, text.scrollBar) == 0xac);
static_assert(sizeof(ScrollTextScreen) == 0xf8);

}  // namespace nfs::frontend
