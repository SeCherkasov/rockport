#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::race { struct RaceParameters; }

namespace nfs::frontend {

// The 0x144-byte allocation is known; the option-menu gaps are left opaque.
struct __attribute__((may_alias)) RaceModeScreen {
    volatile unsigned table;
    unsigned char unk_4[0xc];
    const char* volatile packageName;
    unsigned char unk_14[0xf8];
    volatile unsigned openingPhase;
    unsigned char unk_110[0x14];
    volatile unsigned char refreshPending;
    unsigned char unk_125[3];
    race::RaceParameters* volatile race;
    volatile unsigned otherTextEntryIndex;
    volatile unsigned nameEntryIndex;
    unsigned char unk_134[4];
    volatile unsigned repeatSelectionPrompt;
    void* volatile selectionDialog;
    volatile unsigned char selectionLatched;
    unsigned char unk_141[3];

    static RaceModeScreen* InitializeArguments(RaceModeScreen*, const volatile unsigned*);
    static void* __attribute__((naked, noipa)) Create(void*);
    void Setup();
    static void NFS_THISCALL RefreshAlternativeOptions(RaceModeScreen*);
    static void __attribute__((naked, noipa)) NFS_THISCALL HandleMessage(
        RaceModeScreen*, unsigned message, unsigned first, unsigned second, unsigned third);

private:
    static void* CreateArguments(const volatile unsigned*);
    struct Lifetime;
    struct Creation;
    static void ConstructStorage(void*);
    static void ReleaseBase(void*);
    static void AllocateScreen(void*);
    static void ReleaseAllocation(void*);
    unsigned TitleHash();
    bool AwaitSelection();
    void DispatchMode(unsigned mode);
    void FinishOpening();
    void RefreshAlternativeChildren(int last, bool pairedActions);
    static void HandleMessageArguments(RaceModeScreen*, volatile unsigned*);
    void CreateSelectedCustomRace();
    bool ValidateAlternativeName();
    void SwitchMessagePackage(unsigned package, volatile unsigned*);
    void AcceptRaceMode(volatile unsigned*);
    void CompleteSelectionDialog();
    void RepeatSelectionDialog();
    void RefreshChangedOption();
    void AskToResetOptions();
    void ResetModeOptions();
    void PublishEditedOption();
};

static_assert(sizeof(RaceModeScreen) == 0x144);
static_assert(offsetof(RaceModeScreen, table) == 0);
static_assert(offsetof(RaceModeScreen, packageName) == 0x10);
static_assert(offsetof(RaceModeScreen, openingPhase) == 0x10c);
static_assert(offsetof(RaceModeScreen, refreshPending) == 0x124);
static_assert(offsetof(RaceModeScreen, race) == 0x128);
static_assert(offsetof(RaceModeScreen, otherTextEntryIndex) == 0x12c);
static_assert(offsetof(RaceModeScreen, nameEntryIndex) == 0x130);
static_assert(offsetof(RaceModeScreen, repeatSelectionPrompt) == 0x138);
static_assert(offsetof(RaceModeScreen, selectionDialog) == 0x13c);
static_assert(offsetof(RaceModeScreen, selectionLatched) == 0x140);

}  // namespace nfs::frontend
