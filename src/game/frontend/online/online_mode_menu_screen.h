#pragma once

#include "game/frontend/screens/icon_scroller_menu.h"

namespace nfs::frontend {
// Table 008B7E18; the bit-10 mode factory allocates exactly 0x148 bytes.
struct __attribute__((may_alias)) OnlineModeMenuScreen {
    IconScrollerMenu menu;

    OnlineModeMenuScreen* Initialize(void* setup);
    void Destroy();
    OnlineModeMenuScreen* Delete(const volatile unsigned char* flags);
    static OnlineModeMenuScreen* Create(const volatile unsigned& setup);
    void BuildOptions();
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
    void AppendChoice(unsigned key, unsigned help, unsigned tag, bool taggedConstructor = false);
    void RestoreButtonSelection(unsigned button);
    const char* Package() const;
    void OpenRememberedScreen(volatile unsigned* arguments, bool rememberedName, unsigned name);
    bool HasDeferredReturn() const;
};
static_assert(sizeof(OnlineModeMenuScreen) == 0x148);
static_assert(offsetof(OnlineModeMenuScreen, menu) == 0);
}  // namespace nfs::frontend
