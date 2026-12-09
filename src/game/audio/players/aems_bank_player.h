#pragma once
#include "core/original.h"
#include <cstddef>

namespace nfs::audio {
struct AemsParameter {
    unsigned char kind;
    unsigned char unk_01[3];
    int applied;
    int wanted;
};
static_assert(sizeof(AemsParameter)==12);

// Borrowed player prefix and trailing parameter records. No allocation-size
// or C++ constructor identity is claimed for this variable-length record.
struct AemsBankPlayer {
    static int ApplyEvent(volatile unsigned* incoming);
    static unsigned ApplyEntryLevels(volatile unsigned* incoming);
    static int RefreshBank(volatile unsigned* incoming);
    int ResetPlayback();
    int AdvancePlayback();

    void* owner;
    void* entries;
    int handle;
    signed char currentState;
    unsigned char previousState;
    unsigned char parameterCount;
    unsigned char reportPosition;
    signed char playbackKind;
    unsigned char unk_11[3];
    int selectedEntry;
    int wantedState;

    AemsParameter* Parameters();
private:
    void StartOrResume(signed char current,signed char kind);
    void PublishState(int wanted);
    void UpdatePosition(AemsParameter* position,int voice,volatile unsigned* scratch);
};
static_assert(sizeof(AemsBankPlayer)==0x1c);
static_assert(offsetof(AemsBankPlayer,parameterCount)==0xe);
static_assert(offsetof(AemsBankPlayer,playbackKind)==0x10);
static_assert(offsetof(AemsBankPlayer,wantedState)==0x18);
}
