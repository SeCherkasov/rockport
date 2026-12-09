#pragma once

#include "game/frontend/screens/icon_scroller_menu.h"

namespace nfs::frontend {
// Table 008B7E04; the bit-2 mode factory allocates exactly 0x148 bytes.
struct __attribute__((may_alias)) CustomizationModeScreen {
    IconScrollerMenu menu;

    CustomizationModeScreen* Initialize(void* setup);
    void Destroy();
    CustomizationModeScreen* Delete(const volatile unsigned char* flags);
    static CustomizationModeScreen* Create(const volatile unsigned& setup);
    void BuildChoices();
    void RefreshLabels();
    void HandleMessage(volatile unsigned* arguments);

private:
    struct Lifetime;
    struct Allocation;
    struct OptionConstruction;
    static void ConstructBody(void* payload);
    static void ReleaseBase(void* payload);
    static void AllocateBody(void* payload);
    static void ReleaseAllocation(void* payload);
    static void ConstructOption(void* payload);
    static void ReleaseOption(void* payload);
    void AppendChoice(unsigned key, unsigned help, unsigned table);
    void RestoreButtonSelection(unsigned button);
    void PublishCaptions();
    const char* Package() const;
    void OpenRememberedScreen(volatile unsigned* arguments, unsigned name,
                              bool clearBeforeName);
};
static_assert(sizeof(CustomizationModeScreen) == 0x148);
static_assert(offsetof(CustomizationModeScreen, menu) == 0);
}  // namespace nfs::frontend
