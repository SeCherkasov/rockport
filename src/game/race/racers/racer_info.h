#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/time/gtimer.h"

namespace nfs::race {
struct RacerStandingsQueries;

// Runtime racer record; i686 stride 0x194 (constructor 0x005EB460).
// Unknown words keep their exact positions until their consumers are translated.
struct __attribute__((may_alias)) RacerInfo {
    unsigned racerHandle;
    void* driver;
    unsigned displayName;
    unsigned index;
    int position;
    int driverPosition;
    float distancePercent;
    unsigned char stopFlags[4];
    unsigned char unk_20;
    unsigned char finished;
    unsigned char unk_22[2];
    float checkpointPercent;
    int lapIndex;
    int checkpointIndex;
    union {
        unsigned char unk_30[0xc8];
        struct {
            unsigned unk_30_word;
            unsigned unk_34[16];
            unsigned unk_74;
            unsigned unk_78[16];
            int unk_b8[16];
        };
    };
    int unk_f8;
    float distanceTravelled;
    float topSpeed;
    float finishSpeed;
    float unk_108;
    float raceTimeSample;
    float elapsedTime;
    union { unsigned char unk_114[8]; unsigned unk_114_words[2]; };
    float activeTime;
    float standingsMetric;
    float speedAwardTime;
    float distanceAwardTime;
    union {
        unsigned char unk_12c[0x20];
        struct { float progressTimes[4]; int progressPositions[4]; };
    };
    time::Timer raceTimer;
    time::Timer lapTimer;
    time::Timer checkpointTimer;
    unsigned savedPosition[3];
    float unk_17c;
    union {
        unsigned char unk_180[0x0c];
        unsigned savedHeading[3];
    };
    float savedSpeed;
    union { unsigned char unk_190; unsigned char finishStatisticsCutShort; };
    unsigned char unk_191[3];

    static RacerInfo* Construct(void* storage);
    static RacerInfo* NFS_THISCALL ConstructElement(void* storage);
    static void NFS_THISCALL DestroyElement(void* storage);
    void InitializeIdentity();
    static void NFS_THISCALL MarkChallengeComplete(RacerInfo*);
    void ResetForRace();
    void* ResolveVehicle();
    void ForceStop();
    void SaveStartPosition();
    void PublishPlacement();
    void FinalizeRaceStatistics();
    void FinishRace();
    // The original may return before accessing a nullable racer record.
    static bool ChooseBossName(RacerInfo* racer);
    static unsigned NFS_THISCALL ChooseRandomName(RacerInfo* racer)
        __attribute__((noipa, force_align_arg_pointer));
    void StartLap(int lap);
    void StartRace();
    void StartCheckpoint(int phase);
    void StopTimers(unsigned flagOffset);
    void UpdateProgress(float step);
    // Native TC0 entry retains incoming EAX high16 on an unstamped result.
    static unsigned NFS_THISCALL RecordProgressSplit(RacerInfo*)
        __attribute__((naked, noipa));
#if !defined(__x86_64__)
    bool Precedes(RacerInfo* other);
#endif
    bool Precedes(RacerInfo* other, const RacerStandingsQueries& queries);
    math::Calculation AverageSpeed() const;

private:
    static unsigned RecordProgressSplitCaptured(RacerInfo*, unsigned incoming)
        __attribute__((noipa, force_align_arg_pointer));
    void ResetProgressFields();
    void ClearProgressHistory();
};
#if !defined(__x86_64__)
static_assert(offsetof(RacerInfo, racerHandle) == 0x0);
static_assert(offsetof(RacerInfo, displayName) == 0x8);
static_assert(offsetof(RacerInfo, distancePercent) == 0x18);
static_assert(offsetof(RacerInfo, stopFlags) == 0x1c);
static_assert(offsetof(RacerInfo, finished) == 0x21);
static_assert(offsetof(RacerInfo, checkpointPercent) == 0x24);
static_assert(offsetof(RacerInfo, lapIndex) == 0x28);
static_assert(offsetof(RacerInfo, checkpointIndex) == 0x2c);
static_assert(offsetof(RacerInfo, unk_30_word) == 0x30);
static_assert(offsetof(RacerInfo, unk_34) == 0x34);
static_assert(offsetof(RacerInfo, unk_74) == 0x74);
static_assert(offsetof(RacerInfo, unk_78) == 0x78);
static_assert(offsetof(RacerInfo, unk_b8) == 0xb8);
static_assert(offsetof(RacerInfo, unk_114_words) == 0x114);
static_assert(offsetof(RacerInfo, unk_f8) == 0xf8);
static_assert(offsetof(RacerInfo, distanceTravelled) == 0xfc);
static_assert(offsetof(RacerInfo, topSpeed) == 0x100);
static_assert(offsetof(RacerInfo, finishSpeed) == 0x104);
static_assert(offsetof(RacerInfo, unk_108) == 0x108);
static_assert(offsetof(RacerInfo, raceTimeSample) == 0x10c);
static_assert(offsetof(RacerInfo, elapsedTime) == 0x110);
static_assert(offsetof(RacerInfo, activeTime) == 0x11c);
static_assert(offsetof(RacerInfo, speedAwardTime) == 0x124);
static_assert(offsetof(RacerInfo, distanceAwardTime) == 0x128);
static_assert(offsetof(RacerInfo, progressTimes) == 0x12c);
static_assert(offsetof(RacerInfo, progressPositions) == 0x13c);
static_assert(offsetof(RacerInfo, finishStatisticsCutShort) == 0x190);
static_assert(offsetof(RacerInfo, raceTimer) == 0x14c);
static_assert(offsetof(RacerInfo, lapTimer) == 0x158);
static_assert(offsetof(RacerInfo, checkpointTimer) == 0x164);
static_assert(offsetof(RacerInfo, savedPosition) == 0x170);
static_assert(offsetof(RacerInfo, unk_17c) == 0x17c);
static_assert(offsetof(RacerInfo, savedHeading) == 0x180);
static_assert(offsetof(RacerInfo, savedSpeed) == 0x18c);
static_assert(offsetof(RacerInfo, driver) == 4);
static_assert(offsetof(RacerInfo, index) == 0x0c);
static_assert(offsetof(RacerInfo, position) == 0x10);
static_assert(offsetof(RacerInfo, driverPosition) == 0x14);
static_assert(offsetof(RacerInfo, standingsMetric) == 0x120);
static_assert(offsetof(RacerInfo, unk_190) == 0x190);
static_assert(sizeof(RacerInfo) == 0x194);
#endif
using GRacerInfo = RacerInfo;
}  // namespace nfs::race
