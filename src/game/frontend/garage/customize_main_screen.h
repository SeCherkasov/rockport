#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/frontend/screens/icon_scroller_menu.h"

namespace nfs::frontend {
void NFS_THISCALL Notify_7bfd30(void*, unsigned, unsigned, unsigned, unsigned);

// The observed CustomizeMain allocation. The inherited heat-bar state and its
// cleanup policy remain external; no standalone base allocation is implied.
struct __attribute__((may_alias)) CustomizeMainScreen {
    IconScrollerMenu menu;
    unsigned char unk_148[4];
    unsigned headerSource;
    unsigned selectionWord;
    unsigned savedOption;
    unsigned char heatBar[0x50];
    unsigned unk_1a8;
    union { int pendingUnlocks; unsigned pendingUnlocksWord; };

    static CustomizeMainScreen* Create(void* const& record);
    CustomizeMainScreen* Initialize(void* record);
    void Destroy();
    static void* NFS_THISCALL DestroyEntry(CustomizeMainScreen*);
    void Setup();
    void SetModeLabel(bool enabled);
    void ToggleGarageMode();
    void Refresh();
    void HandleMessage(unsigned message, unsigned first, unsigned second,
                       unsigned third);

private:
    void ResetScrollState();
    void HandleMessageArguments(const unsigned& message, const unsigned& first,
                                const unsigned& second, const unsigned& third);
    friend void NFS_THISCALL Notify_7bfd30(
        void*, unsigned, unsigned, unsigned, unsigned);
};
static_assert(sizeof(CustomizeMainScreen) == 0x1b0);
static_assert(offsetof(CustomizeMainScreen, headerSource) == 0x14c);
static_assert(offsetof(CustomizeMainScreen, selectionWord) == 0x150);
static_assert(offsetof(CustomizeMainScreen, savedOption) == 0x154);
static_assert(offsetof(CustomizeMainScreen, heatBar) == 0x158);
static_assert(offsetof(CustomizeMainScreen, unk_1a8) == 0x1a8);
static_assert(offsetof(CustomizeMainScreen, pendingUnlocks) == 0x1ac);
}  // namespace nfs::frontend
