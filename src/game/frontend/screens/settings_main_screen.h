#pragma once

#include "game/frontend/screens/icon_scroller_menu.h"

namespace nfs::frontend {

// Table 89E52C and factory 570660 describe a 14Ch object with a complete menu
// prefix. The final byte selects the in-race options presentation.
struct __attribute__((may_alias)) SettingsMainScreen {
    IconScrollerMenu menu;
    unsigned char inRace;
    unsigned char unk_149[3];

    static SettingsMainScreen* NFS_THISCALL Initialize(
        SettingsMainScreen* screen, void* setup);
    static void __attribute__((naked, noipa)) NFS_THISCALL
    Destroy(SettingsMainScreen* screen);
    static SettingsMainScreen* __attribute__((naked, noipa)) NFS_THISCALL
    Delete(SettingsMainScreen* screen, unsigned flags);
    static void __attribute__((naked, noipa)) NFS_THISCALL
    Notify(SettingsMainScreen* screen, unsigned message, unsigned first,
           unsigned second, unsigned third);
    static void NFS_THISCALL Populate(SettingsMainScreen* screen);
    static SettingsMainScreen* Create(void* const& setup);

private:
    enum class TransitionAction : unsigned {
        Remember = 0x911ab364u,
        Choose = 0x0c407210u,
        Reset = 0xb5af2461u,
        Finished = 0xe1fde1d1u
    };
    // ReadVisibilityState captures the button result and the later active byte.
    struct VisibilityState {
        unsigned packed;
        bool RestoresSelection() const { return (packed >> 8) != 0; }
        unsigned ButtonVisibility() const { return packed & 0xffu; }
    };
    struct Construction;
    struct Allocation;
    struct Row;
    struct RowConstruction;
    struct ArenaConstruction;
    static void ConstructStorage(void* payload);
    static void ReleaseConstruction(void* payload);
    static void AllocateStorage(void* payload);
    static void ReleaseAllocation(void* payload);
    static void ConstructRow(void* payload);
    static void ReleaseRow(void* payload);
    static void ConstructArenaHead(void* payload);
    static void ReleaseArenaHead(void* payload);
    static void NFS_STDCALL SelectExtendedOptions(
        unsigned message, unsigned key, unsigned first, unsigned second, unsigned third);
    static SettingsMainScreen* DeleteArguments(
        SettingsMainScreen* screen, const volatile unsigned char* flags);
    static void Route(SettingsMainScreen* screen, volatile unsigned* arguments);
    void AddRow(const Row& row);
    void AppendSettingsRows();
    void ApplyScrollerVisibility(VisibilityState visibility);
    unsigned ReadVisibilityState();
    void SetCaptionAndRefresh();
    void ClearTransitionAndRemember(const unsigned* payload);
    void ResetCurrentEntry();
    void HandleRemember(const unsigned* payload);
    void HandleChoose(unsigned first, unsigned second, unsigned third);
    void FinishTransition(volatile unsigned* arguments);
    void OpenSelectedPage(void* registry, unsigned page);
};

static_assert(sizeof(SettingsMainScreen) == 0x14c);
static_assert(offsetof(SettingsMainScreen, menu) == 0);
static_assert(offsetof(SettingsMainScreen, inRace) == 0x148);

}  // namespace nfs::frontend
