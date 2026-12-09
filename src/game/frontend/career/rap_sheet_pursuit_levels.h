#pragma once

#include "game/frontend/screens/base_screen.h"

namespace nfs::frontend {
// Native 571260 allocates 0x38 bytes; table 89EAF8 has Delete/Notify/input slots.
struct __attribute__((may_alias)) RapSheetPursuitLevelsScreen {
    BaseScreen base;
    unsigned selectedKey;
    unsigned currentButtonKey;
    unsigned focusedKey;

    struct __attribute__((may_alias)) RowArguments { unsigned field; void* button; unsigned statistic; };
    RapSheetPursuitLevelsScreen* Initialize(void* setup);
    void Destroy();
    RapSheetPursuitLevelsScreen* Delete(const volatile unsigned& flags);
    static RapSheetPursuitLevelsScreen* Create(void* const volatile& setup);
    void PublishRows();
    void PublishProfile();
    void PublishRow(unsigned field, void* button, unsigned statistic);
    static void PublishRowIncoming(RapSheetPursuitLevelsScreen* screen,
                                   const volatile RowArguments& arguments);
    void HandleMessage(unsigned message, void* payload);
    void RestoreSelection();
    void PreviewSelection(void* payload);
    void OpenSelectedStatistic();

private:
    struct Construction;
    struct Allocation;
    static void ConstructBody(void* payload);
    static void ReleaseBase(void* payload);
    static void AllocateBody(void* payload);
    static void ReleaseAllocation(void* payload);
};
static_assert(sizeof(RapSheetPursuitLevelsScreen) == 0x38);
static_assert(offsetof(RapSheetPursuitLevelsScreen, selectedKey) == 0x2c);
static_assert(offsetof(RapSheetPursuitLevelsScreen, currentButtonKey) == 0x30);
static_assert(offsetof(RapSheetPursuitLevelsScreen, focusedKey) == 0x34);
static_assert(sizeof(RapSheetPursuitLevelsScreen::RowArguments) == 12);
}
