#pragma once

#include "game/frontend/screens/icon_scroller_menu.h"

namespace nfs::frontend {

// The observed main-menu prefix. Storage beyond the latch is not inferred.
struct __attribute__((may_alias)) MainMenuScreen {
    IconScrollerMenu menu;
    unsigned char statisticsVisible;

    static __attribute__((noipa, force_align_arg_pointer,
                          optimize("no-optimize-sibling-calls")))
    MainMenuScreen* Create(void* setup);
    MainMenuScreen* Initialize(void* setup);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        Destroy(MainMenuScreen* screen);
    static MainMenuScreen* NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        Delete(MainMenuScreen* screen, unsigned flags);
    void ResetNetworkSession();
    void BuildOptions();
    void RefreshProfile();
    // A non-null result is opened by the ABI front using its actual argument cells.
    const char* HandleMessage(unsigned message, unsigned first,
                              unsigned second, unsigned third);

private:
    struct Creation;
    static MainMenuScreen* CreateBorrowed(void* const volatile* originalSetup);

    static MainMenuScreen* __attribute__((noipa, force_align_arg_pointer))
        DeleteBorrowed(MainMenuScreen* screen, const volatile unsigned char* flags);

    struct OptionSpec;
    void AppendChoice(const OptionSpec& choice);
    void BuildCatalogue(bool restricted);
    void PublishSelection();
    void ToggleStatistics();
    const char* ReturnDestination();
    void PublishPercent(unsigned label, unsigned count, const char* suffix);
    void PublishGroup(unsigned label, bool hidden);
    void* FindProfileWidget(const char* package, unsigned key);
};
static_assert(offsetof(MainMenuScreen, menu) == 0);
static_assert(offsetof(MainMenuScreen, statisticsVisible) == 0x148);
static_assert(offsetof(MainMenuScreen, menu) + offsetof(IconScrollerMenu, base) +
              offsetof(BaseScreen, packageName) == 0x10);
static_assert(offsetof(MainMenuScreen, menu) + offsetof(IconScrollerMenu, scroller) == 0x2c);

}  // namespace nfs::frontend
