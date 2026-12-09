#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/frontend/screens/icon_scroller_menu.h"

namespace nfs::frontend {
void NFS_THISCALL HandleRoutedScreen_7bb870(void*, unsigned, unsigned, unsigned, unsigned);
// The observed CustomizeSub allocation; the following tables belong to other screens.
struct __attribute__((may_alias)) CustomizeSubScreen {
    IconScrollerMenu menu;
    unsigned char unk_148;
    unsigned char unk_149[3];
    const char* volatile returnPackage;
    union { volatile unsigned category; volatile int categorySigned; };
    volatile unsigned initialSelection;
    unsigned char heatMeter[0x50];
    union { volatile unsigned firstSelectionWord; void* volatile firstSelection; };
    union { volatile unsigned secondSelectionWord; void* volatile secondSelection; };
    volatile unsigned captionHash;

    static CustomizeSubScreen* Create(void* const& setup);
    CustomizeSubScreen* Initialize(void* setup);
    void Destroy();
    static void* NFS_THISCALL DestroyEntry(CustomizeSubScreen*);
    void HandleMessage(unsigned message, unsigned first, unsigned second, unsigned third);
    void Refresh();
    void BuildCategories();
    void BuildCategory801();
    void BuildCategory802();
    void BuildCategory803();
    void BuildCategory103();
    void BuildCategory302();
    void BuildCategory305();
    void BuildCategory50x();

private:
    void HandleMessageArguments(const unsigned& message, const unsigned& first,
                                const unsigned& second, const unsigned& third);
    friend void NFS_THISCALL HandleRoutedScreen_7bb870(void*, unsigned, unsigned, unsigned, unsigned);
    void FlushSelection(unsigned argument);
    bool FinishAgainst(unsigned marker);
    void FinishWithFallback(unsigned marker);
};
static_assert(sizeof(CustomizeSubScreen) == 0x1b4);
static_assert(offsetof(CustomizeSubScreen, returnPackage) == 0x14c);
static_assert(offsetof(CustomizeSubScreen, category) == 0x150);
static_assert(offsetof(CustomizeSubScreen, initialSelection) == 0x154);
static_assert(offsetof(CustomizeSubScreen, heatMeter) == 0x158);
static_assert(offsetof(CustomizeSubScreen, firstSelectionWord) == 0x1a8);
static_assert(offsetof(CustomizeSubScreen, secondSelectionWord) == 0x1ac);
static_assert(offsetof(CustomizeSubScreen, captionHash) == 0x1b0);
}  // namespace nfs::frontend
