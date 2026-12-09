#pragma once

#include <cstddef>
#include "game/race/status/route_lengths.h"
#include "core/original.h"
#include "game/race/racers/racer_info.h"
#include "game/race/status/catch_up_runtime.h"
#include "game/sim/vehicle_cache_interface.h"
#include "game/sim/interface_registry.h"
#include "game/containers/vector_storage.h"

namespace nfs::race {
struct RaceBin;
struct RaceParameters;
struct PostRaceRatingArguments;

// Race state shared with binary consumers. The racer stride is established
// by the original 0x00603720 constructor and all race-table iteration.
struct __attribute__((may_alias)) RaceStatus {
    static const char* NativeTypeName();
    static int NFS_THISCALL ReadRacerCount(const RaceStatus*) __attribute__((noipa));
    sim::VehicleCacheInterface vehicleMembership;
    sim::InterfaceRegistry interfaces;
    RacerInfo racers[16];
    int racerCount;
    unsigned char loadingFlag;
    unsigned char pad_195d[3];
    union { unsigned unk_1960; unsigned racePhase; };
    int mode;
    void* parameters;
    void* binBarriers;
    time::Timer masterTimer;
    union { unsigned char unk_197c[4]; struct { unsigned char timerPauseRequested; unsigned char pad_197d[3]; }; };
    float bonusTime;
    unsigned taskTime;
    union { unsigned char pad_1988[2]; struct { unsigned char unk_1988; union { unsigned char unk_1989; unsigned char timeExpired; }; }; };
    unsigned char activelyRacing;
    unsigned char unk_198b;
    union { unsigned unk_198c; int lastNotifiedSecond; };
    void* checkpointModel;
    void* checkpointEmitters;
    union {
        unsigned char pad_1998[8];
        struct { union { unsigned char unk_1998; unsigned char binEntryPending; }; unsigned char pad_1999[3]; union { unsigned unk_199c; unsigned pendingActivity; }; };
    };
    unsigned volatile activeRaceTriggers;
    unsigned char loadingNotificationArmed;
    union { unsigned char unk_19a5; unsigned char binTransitionRequested; };
    unsigned char pad_19a6[2];
    unsigned checkpointAllocator;
    union {
        containers::VectorStorage checkpointWords;
        struct { void* checkpointFirst; unsigned field_19b0; void* checkpointEnd; };
    };
    void* nextCheckpoint;
    union {
        unsigned char pad_19bc[0x2a80];
        struct { unsigned resetGridWords[0xa0]; unsigned resetMatrixWords[0xa00]; };
    };
    RaceLengths lengths;
    union {
        unsigned char unk_4490[4];
        struct { union { unsigned char transitionPending; unsigned char postRaceRatingAdjusted; }; unsigned char unk_4491[3]; };
    };
    CatchUpState catchUp;
    unsigned field_4504;
    unsigned char pad_4508[0x40];
    unsigned char field_4548;
    unsigned char field_4549;
    unsigned char pad_454a[2];
    unsigned unk_454c;
    unsigned unk_4550;
    unsigned char hasBeenWon;
    unsigned char pad_4555[3];

    RaceStatus* Initialize();
    void Destroy();
    RaceStatus* Delete(const volatile unsigned& flags);
    static RaceStatus* Create();

    void ResetRaceProgress();
    static void NFS_THISCALL SetHasBeenWon(RaceStatus*, unsigned)
        __attribute__((naked, noipa));
    static void NFS_THISCALL RequestBinEntry(RaceStatus*);
    static void NFS_THISCALL EnterSuddenDeath(RaceStatus*);
    void EnterBin(const volatile unsigned& number);
    // The original step word is later reused as the frame notification scratch.
    void UpdateFrame(volatile unsigned& scratch);

    // Native 603220 also returns full physical replies on refusal paths.
    static unsigned NFS_THISCALL ClearBinScoreFlag2(RaceStatus* status)
        __attribute__((naked, noipa));

    void EnterRace();
    void LeaveRace();
    void AdjustPostRaceRating(int reason, void* source);
    // Native entry borrows both original words, later reused as F32 scratch.
    void AdjustPostRaceRating(volatile PostRaceRatingArguments& arguments);

    static void DisableBarriers();
    static void NFS_THISCALL ResetRoads(RaceStatus* status);
    void EnableBinBarriers();
    static void NFS_THISCALL ApplyRaceBarriers(RaceStatus* status);
    void ClearRacers();
    void StopMasterTimer();
    static bool NFS_THISCALL HasUnreadyAudible(RaceStatus* status);
    static bool NFS_THISCALL HasUnreadyRenderable(RaceStatus* status);
    int IsLoading();
    void NotifyScriptWhenLoaded();
    void AddCheckpoint(unsigned value);
    void AwardBonusTime(float bonus);
    void SetNextCheckpointPosition(void* trigger);
    void AddRacer(void* driver);
    RacerInfo* AddPlayerRecord(void* player);
    static RacerInfo* NFS_THISCALL AddPlayerRecordEntry(RaceStatus*, void*)
        __attribute__((naked, noipa));
    // The native zero-player path need not access a nullable status.
    static RacerInfo* FindWinningPlayerInfo(RaceStatus* status);
    static RacerInfo* NFS_THISCALL FindWinningPlayerInfoEntry(RaceStatus*)
        __attribute__((noipa, force_align_arg_pointer));
    // The inner policy preserves the physical high24 reply of byte providers.
    static unsigned NFS_THISCALL AllowsRacerVehicle(RaceStatus*, sim::RegisteredInterface*)
        __attribute__((noipa, force_align_arg_pointer));
    // Vehicle-cache slot2: two original argument homes, normalized full EAX.
    static unsigned NFS_THISCALL AllowsVehicle(RaceStatus*, sim::RegisteredInterface*,
                                               sim::RegisteredInterface*)
        __attribute__((naked, noipa));
    static void FinalizeRaceStats(RaceStatus* status);
    void StartMasterTimer();
    long double RemainingTime();
    void SetCheckpointTime(unsigned first, unsigned second, unsigned third, float value);
    void SortCheckpointRankings();
    void SortStandings();
    void DetermineRaceLength();
    void InitializeCatchUp();
    void ReadCatchUpCurves(const char* first, const char* second);
    void ReadCatchUpInput();
    // A forced result may not access status, so it remains an explicit pointer.
    static bool ComputeCatchUp(RaceStatus* status, void* speedSource, void* tuning,
                               float* firstAnswer, float* secondAnswer, unsigned flag);

    RacerInfo* RacerAt(unsigned index) { return &racers[index]; }

private:
    static RacerInfo* AddPlayerRecordIncoming(RaceStatus*, void* const volatile*)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned AllowsVehicleIncoming(RaceStatus*, const volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned ClearBinScoreFlag2Captured(RaceStatus* status, unsigned incoming)
        __attribute__((noipa, force_align_arg_pointer));

    unsigned RefreshBarrierCount();
    void PublishRaceBarrier(unsigned index, unsigned frame);
    static void FinishRaceBarrierPublication();

    struct StandingsOrder;
    void CaptureStandingsOrder(StandingsOrder&);
    unsigned char ReadStandingsMode();
    void OrderStandings(StandingsOrder&, unsigned char byProgress);
    void PublishStandingsPlaces(const StandingsOrder&);

    struct RouteLengthScratch;
    void ResetRouteLength();
    void CaptureRouteSamples(RaceParameters&, RouteLengthScratch&);
    void MeasureRouteSegments(RaceParameters&, const RouteLengthScratch&);
    void MarkRouteRoads(RouteLengthScratch&);
    void CollectRouteNodes();

    struct FrameNotification;
    void ServiceBinTransition();
    void StepRacers(volatile unsigned& step, int count);
    void RetireExpiredRacer(RacerInfo* racer);
    void ExpireRaceTime(volatile unsigned& scratch);
    void FinishFrameLoading(volatile unsigned& scratch);
    bool FrameTimeLimitEnabled();
    void CaptureFrameElapsed(volatile unsigned& scratch);
    void NotifyElapsedSecond(volatile unsigned& scratch);
    void SynchronizeFrameClock();
    void PostFrameTime(volatile unsigned& scratch);
    void PostExpiredTime(volatile unsigned& scratch);
    void PostLoadingComplete(volatile unsigned& scratch);
    static void PostFrameNotification(FrameNotification&);
    static void* ConstructFrameTime(FrameNotification*);
    static void* ConstructExpiredTime(FrameNotification*);
    static void* ConstructLoadingComplete(FrameNotification*);

    struct Lifetime;
    struct Allocation;
    static void ConstructLifetime(void*);
    static void DestroyLifetime(void*);
    static void ReleaseLifetimeCredit(void*);
    static void ReleaseRemainingLifetime(void*);
    static void AllocateLifetime(void*);
    static void ReleaseAllocation(void*);
    void InitializeRaceState(Lifetime&);
    void InitializeCatchUpDefaults();
    void ReleaseCheckpointEffects();
    void ReleaseCheckpointWords();
    void ReleaseRacerArray();

    void ClearProgressGrids();
    void RestartRaceTimer();
    void RefreshBinVault(RaceBin* bin);
    void StartBinActivity();
    void CountActiveRaceTriggers();
    bool EntryNeedsAutoSave();
    bool CaptureChallengeExit();
    void ResetForFreeRoam();
    void CompleteFreeRoamTransition(bool challenge);
    static void ActivateListedSimulables();
    static void SettleListedSimulables();
    static void SettleSimulable(void* simulable);
    static void* NextListedSimulable(void* simulable);
    static void PostTransitionEvent(bool autoSave);
    struct TransitionEvent;
    static void ConstructTransitionEvent(void* payload);
    static void CancelTransitionEvent(void* payload);
};

static_assert(offsetof(RaceStatus, vehicleMembership) == 0);
static_assert(offsetof(RaceStatus, interfaces) == 8);
static_assert(offsetof(RaceStatus, unk_1998) == 0x1998);
static_assert(offsetof(RaceStatus, unk_199c) == 0x199c);
static_assert(offsetof(RaceStatus, checkpointAllocator) == 0x19a8);
static_assert(offsetof(RaceStatus, checkpointWords) == 0x19ac);
static_assert(offsetof(RaceStatus, checkpointEnd) == 0x19b4);
static_assert(offsetof(RaceStatus, unk_454c) == 0x454c);
static_assert(offsetof(RaceStatus, unk_4550) == 0x4550);
static_assert(offsetof(RaceStatus, hasBeenWon) == 0x4554);
static_assert(sizeof(RaceStatus) == 0x4558);
static_assert(offsetof(RaceStatus, timerPauseRequested) == 0x197c);
static_assert(offsetof(RaceStatus, timeExpired) == 0x1989);
static_assert(offsetof(RaceStatus, lastNotifiedSecond) == 0x198c);
static_assert(offsetof(RaceStatus, binEntryPending) == 0x1998);
static_assert(offsetof(RaceStatus, pendingActivity) == 0x199c);
static_assert(offsetof(RaceStatus, binTransitionRequested) == 0x19a5);
static_assert(offsetof(RaceStatus, unk_198c) == 0x198c);
static_assert(offsetof(RaceStatus, resetGridWords) == 0x19bc);
static_assert(offsetof(RaceStatus, resetMatrixWords) == 0x1c3c);

static_assert(offsetof(RaceStatus, racerCount) == 0x1958);
static_assert(offsetof(RaceStatus, loadingFlag) == 0x195c);
static_assert(offsetof(RaceStatus, unk_1960) == 0x1960);
static_assert(offsetof(RaceStatus, racePhase) == 0x1960);
static_assert(offsetof(RaceStatus, activeRaceTriggers) == 0x19a0);
static_assert(offsetof(RaceStatus, transitionPending) == 0x4490);
static_assert(offsetof(RaceStatus, postRaceRatingAdjusted) == 0x4490);
static_assert(offsetof(RaceStatus, catchUp) + offsetof(CatchUpState, postRaceRating) == 0x449c);
static_assert(offsetof(RaceStatus, mode) == 0x1964);
static_assert(offsetof(RaceStatus, parameters) == 0x1968);
static_assert(offsetof(RaceStatus, binBarriers) == 0x196c);
static_assert(offsetof(RaceStatus, bonusTime) == 0x1980);
static_assert(offsetof(RaceStatus, taskTime) == 0x1984);
static_assert(offsetof(RaceStatus, activelyRacing) == 0x198a);
static_assert(offsetof(RaceStatus, checkpointModel) == 0x1990);
static_assert(offsetof(RaceStatus, checkpointEmitters) == 0x1994);
static_assert(offsetof(RaceStatus, loadingNotificationArmed) == 0x19a4);
static_assert(offsetof(RaceStatus, field_19b0) == 0x19b0);
static_assert(offsetof(RaceStatus, nextCheckpoint) == 0x19b8);
static_assert(offsetof(RaceStatus, field_4504) == 0x4504);
static_assert(offsetof(RaceStatus, field_4548) == 0x4548);
static_assert(offsetof(RaceStatus, field_4549) == 0x4549);

static_assert(offsetof(RaceStatus, racers) == 0x18);
static_assert(offsetof(RaceStatus, masterTimer) == 0x1970);
static_assert(offsetof(RaceStatus, lengths) == 0x443c);
static_assert(offsetof(RaceStatus, catchUp) == 0x4494);
using GRaceStatus = RaceStatus;

}  // namespace nfs::race
