#pragma once

#include "game/frontend/screens/icon_scroller_menu.h"

namespace nfs::race { struct RaceParameters; }

namespace nfs::frontend {

// Both factory branches allocate 0x14c; the last three bytes are not initialized.
struct __attribute__((may_alias)) PauseMenuScreen {
    IconScrollerMenu menu;
    unsigned char restricted;
    unsigned char unk_149[3];

    PauseMenuScreen* Initialize(void* setup);
    void Destroy();
    static void* Create(void* const& setup);
    unsigned FilterNavigation(unsigned key, const unsigned& fallback);
    void Refresh();
    void BuildOptions();
    void HandleMessage(unsigned key, unsigned third, volatile unsigned* arguments);

    // The option callback has five stack words; its ECX is not a screen receiver.
    static void ConfirmQuitToFrontEnd(void* target, unsigned key);
    static void NFS_STDCALL ConfirmQuitToFrontEndEntry(void*, unsigned, unsigned,
        unsigned, unsigned) __attribute__((naked, noipa));

private:
    static unsigned QuitConfirmationText(void* initialRace);
    static void ConfirmQuitToFrontEndIncoming(volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    enum class Choice {
        ResumeRace, SwitchToTuning, RestartRace, SwitchToOptions, ResumeFreeRoam,
        QuitMainMenu, QuitQuickRace, QuitRaceToFreeRoam, QuitRace
    };
    struct ChoiceSpec;
    void AppendChoice(const ChoiceSpec& choice);
    void Append(Choice choice, unsigned help = 0);
    void AppendInline(Choice choice, unsigned help = 0);
    bool PrepareRestrictedSelection();
    void BuildRestrictedOptions();
    void BuildRaceOptions(bool raceInProgress,
                          const race::RaceParameters* const volatile& parameters);
    void BuildFreeRoamOptions();
    void ClearCurrentChild();
    void RestartSelection();
    void ExecutePendingAction(volatile unsigned& allocationCell);
};
static_assert(sizeof(PauseMenuScreen) == 0x14c);
static_assert(offsetof(PauseMenuScreen, restricted) == 0x148);
static_assert(offsetof(PauseMenuScreen, unk_149) == 0x149);
static_assert(offsetof(PauseMenuScreen, menu) + offsetof(IconScrollerMenu, scroller) == 0x2c);
static_assert(offsetof(IconScrollerMenu, scroller) + offsetof(IconScroller, targetColor) == 0x120);
static_assert(offsetof(IconScrollerMenu, scroller) + offsetof(IconScroller, sourceColor) == 0x124);

}  // namespace nfs::frontend
