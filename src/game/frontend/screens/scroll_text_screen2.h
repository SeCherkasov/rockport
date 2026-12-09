#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/frontend/screens/base_screen.h"
#include "game/frontend/widgets/fe_scroll_bar.h"
#include "game/frontend/widgets/text_scroller.h"

namespace nfs::frontend {

// UIOnlineNews screen storage, allocated by the 0x78de30 factory.
struct __attribute__((may_alias)) ScrollTextScreen2 {
    struct ButtonBinding { unsigned key; unsigned unk_04; int answer; };
    BaseScreen base;
    ButtonBinding buttons[2];
    unsigned char buttonCount;
    unsigned char unk_45[3];
    void* listener;
    FEScrollBar scrollBar;
    TextScroller text;
    unsigned char unk_fc[4];

    static ScrollTextScreen2* __attribute__((naked, noipa)) NFS_THISCALL Initialize(
        void* storage, void* setup);
    static void __attribute__((naked, noipa)) NFS_THISCALL Notify(
        ScrollTextScreen2*, unsigned message, void* query, unsigned third, unsigned fourth);
    static int NFS_THISCALL LookupButton(ScrollTextScreen2*, unsigned question, void* query);
    static int NFS_THISCALL QueryScroll(ScrollTextScreen2*, unsigned question, int fallback);
    static void NFS_THISCALL Destroy(ScrollTextScreen2*);
    static ScrollTextScreen2* __attribute__((naked, noipa)) Create(void* setup);
    static ScrollTextScreen2* __attribute__((naked, noipa)) NFS_THISCALL Delete(
        ScrollTextScreen2*, unsigned flags);

private:
    struct Lifetime;
    struct Creation;
    struct NotificationTail;
    static ScrollTextScreen2* InitializeArguments(ScrollTextScreen2*, volatile unsigned*);
    static void ConstructStorage(void*);
    static void ReleaseConstruction(void*);
    static void DestroyTextForUnwind(void*);
    static void ReleaseExceptionalBase(void*);
    static void DestroyStorage(void*);
    static bool ProcessNotification(ScrollTextScreen2*, volatile unsigned*, NotificationTail*);
    static ScrollTextScreen2* CreateArguments(volatile unsigned*);
    static void CreateStorage(void*);
    static void ReleaseCreation(void*);
    static ScrollTextScreen2* DeleteArguments(ScrollTextScreen2*, volatile unsigned char*);
    static void __attribute__((naked, noipa)) CleanupAllocation(void*, unsigned, unsigned);
};

static_assert(sizeof(ScrollTextScreen2::ButtonBinding) == 0xc);
static_assert(offsetof(ScrollTextScreen2, buttons) == 0x2c);
static_assert(offsetof(ScrollTextScreen2, buttonCount) == 0x44);
static_assert(offsetof(ScrollTextScreen2, listener) == 0x48);
static_assert(offsetof(ScrollTextScreen2, scrollBar) == 0x4c);
static_assert(offsetof(ScrollTextScreen2, text) == 0xa8);
static_assert(offsetof(ScrollTextScreen2, text.scrollBar) == 0xb0);
static_assert(offsetof(ScrollTextScreen2, text.visibleRows) == 0xd8);
static_assert(offsetof(ScrollTextScreen2, text.lineCount) == 0xdc);
static_assert(offsetof(ScrollTextScreen2, text.firstRow) == 0xf0);
static_assert(sizeof(ScrollTextScreen2) == 0x100);

}  // namespace nfs::frontend
