#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::ai {

struct PursuitTick;
namespace formation { struct CircleArguments; struct ScratchVector; }

// 0x00442D40 constructs this address point at AIPursuit+0x48.
// 0x0042E207/0x0042E20D write its table and interface-list pointer.
struct IPursuitPrefix {
    unsigned field_00;
    void* field_04;
};
static_assert(offsetof(IPursuitPrefix, field_04) == 0x4);
static_assert(sizeof(IPursuitPrefix) == 0x8);

// Contingent pairs are observed at whole-object offsets 0xd4/0xd8.
struct __attribute__((may_alias)) PursuitContingentPair {
    unsigned key;
    unsigned weight;
};
struct PursuitContingentStorage {
    unsigned unknown00;
    PursuitContingentPair* volatile first;
    PursuitContingentPair* volatile last;
    union { unsigned unknown0c; PursuitContingentPair* volatile capacity; };
};
static_assert(sizeof(PursuitContingentPair) == 8);
static_assert(offsetof(PursuitContingentStorage, first) == 4);
static_assert(offsetof(PursuitContingentStorage, last) == 8);
static_assert(offsetof(PursuitContingentStorage, capacity) == 0x0c);
static_assert(sizeof(PursuitContingentStorage) == 0x10);

// AIPursuit (zAI.obj), as its methods read it, from the object base.
// Every offset is proven by a body that reads or writes it; a word read
// under two types stays At<> in the bodies and is not a field here.
// The base is where the constructor 0x00442D00 starts: it stores the
// vtables at +0x0, +0x8, +0x2C, +0x38 and +0x48 (the pursuit interface),
// and 0x00443270 allocates it with `push 0x28c`. Most methods are slots
// of the interface at +0x48 and get `this` 0x48 above the base; OnAttached
// and OnDetached get it 0x38 above, OnTask 0x8 above.
// The fields at +0x1DC, +0x26C, +0x270, +0x274 are from the bodies at
// 0x00419680, 0x00423DF0, found through the tables its constructor stores.
// The words at +0x68, +0x17C..+0x1D4, +0x260 and +0x284 are from the bodies
// outside the tables (the interface getters and counters at 0x004339xx,
// 0x0040AA00, 0x0042B550, 0x00423DF0); a word read signed in one body and
// unsigned in another is one field, the other sign a cast in the body.
// The field at +0x10C is from the body at 0x0040AA80.
struct AIPursuit {
    AIPursuit* Initialize();
    static void* Create(unsigned first, unsigned second, unsigned third);
    void Destroy();
    static AIPursuit* NFS_THISCALL Delete(AIPursuit* self, unsigned flags);
    // Interface status and bounded control, native address point at +0x48.
    unsigned LockPursuitLimits();
    unsigned CalculateStateCost() const;
    void EndFormation();
    unsigned PlayerPursuitReply();
    unsigned EndDecisionReply();
    unsigned AttachRoadblock(void* block);
    long double FinisherTimeRemaining();
    void* FindLevelAttributes();
    unsigned AirSupportAvailabilityReply();
    static unsigned NFS_THISCALL AirSupportAvailabilityEntry(IPursuitPrefix*);
    static float* NFS_THISCALL LastKnownLocationEntry(IPursuitPrefix*);
    unsigned HelicopterMembershipReply();
    static unsigned SupportVehicleReply(void* vehicle);
    unsigned Bail();
    void* NearestRoadblockCop(unsigned* distance);
    int RemainingWaveAllowance() const;
    bool OnTask(unsigned task, volatile unsigned& elapsedWord);
    void UpdateFormation(unsigned elapsedWord);
    void UpdateJerkForTask(unsigned elapsedWord, unsigned char statistics);
    unsigned char AssignCircle(void* cops, int count, float inner, float outer);
    void UpdateOutOfFormationOffsets();
    static void __attribute__((naked, noipa)) NFS_THISCALL SelectFormationSpots(
        AIPursuit*, const formation::ScratchVector*, formation::ScratchVector*);
    void* GetSupportAttributes();
    void* RequestGroundSupport();
    const char* SelectRequestedVehicle();
    void RemoveUnwantedVehicles();
    void CullVehicles(unsigned name, int limit);
    static void NFS_THISCALL CullVehiclesEntry(AIPursuit*, unsigned name, int limit);
    void Attach(void* attachment);
    void Detach(void* attachment);
    // 440260 receives the IPursuit address point and one original vehicle word.
    static unsigned NFS_THISCALL CountContingentEntry(IPursuitPrefix*, void* vehicle);
    unsigned CountContingentVehicle(void* vehicle);
    void TrackVehicleCounts();
    void NotifyCopDestroyed(void* source);
    void NotifyCopDamaged(void* cop);
    void SpikesHit(void* hit);
    void NotifyPropertyDamage(unsigned amount);
    int CanShowBusted() const;
    int RequestRoadblock();
    int IsAttemptingToReacquire() const;
    bool ContingentHasActiveCops() const;
    void EndPursuitEnteringSafehouse();
    long double GetCooldownTimeRequired() const;
    unsigned* GetMostRecentDestroyedVehicleType(unsigned* output) const;

private:
    struct Lifetime;
    struct Creation;
    static void InitializeParts(void*);
    static void CreateParts(void*);
    static void ReleaseCreation(void*);
    void InitializePursuitPrefix();
    void RestoreInitializationTables();
    void InitializeSupportDefaults();
    void InitializeTaskStorage();
    void InitializeHeatRange();
    void InitializePursuitGoal();
    static void DestroyParts(void*);
    static void ReleaseLifetimePart(void*);
    static void UnwindLifetimeParts(void*);
    void RestoreLifetimeTables();
    void DetachLifetimeWork();
    void ReleaseContingentStorage();
    void DestroyPursuitInterface();
    friend struct PursuitContingentEntry;
    unsigned CountContingentArgument(const volatile unsigned& vehicle);
    bool IncrementContingentKey(unsigned key, unsigned& reply);
    unsigned AppendContingentKey(unsigned key, const volatile unsigned& vehicle);
    struct StateCostCapture;
    StateCostCapture CaptureStateCosts() const;
    static unsigned CombineStateCosts(const StateCostCapture& costs);
    void* QueryTargetController();
    static unsigned ScanAirSupportOptions(void* support);
    unsigned PublishPursuitLimits(void* record);
    friend struct PursuitJerkEntries;
    struct JerkTrackingStep;
    void UpdateJerkArgument(volatile float& elapsed);
    static void PrepareJerkDistance(void*);
    void AdvanceJerkPosition(JerkTrackingStep&);
    void AdvanceJerkDistance(JerkTrackingStep&);
    long double ReadJerkTargetLevel(const JerkTrackingStep&);
    long double AdvanceJerkLevel(long double wanted, const volatile float& fraction);
    void ApplyJerkHysteresis(long double ratio);
    friend struct PursuitFormationEntries;
    struct FormationScratch;
    static void SelectFormationSpotsArguments(AIPursuit*, volatile unsigned*);
    struct FormationUpdate;
    struct OffsetUpdate;
    struct CircleUpdate;
    void UpdateFormationArgument(const volatile unsigned& elapsedWord);
    unsigned char AssignCircleArgument(formation::CircleArguments& arguments);
    static void RunFormationUpdate(void*);
    static void RunOffsetUpdate(void*);
    static void ReleaseFormationPart(void*);
    static void UnwindFormationParts(void*);
    static void RunCircleUpdate(void*);
    static void UnwindCircleUpdate(void*);
    void GatherFormationParticipants(FormationUpdate&);
    void MatchFormationParticipants(FormationUpdate&);
    void MeasureFormationParticipants(FormationUpdate&);
    void AdvanceFormationState(FormationUpdate&);
    void GatherUnformedParticipants(OffsetUpdate&);
    void MatchUnformedParticipants(OffsetUpdate&);
    void GatherCircleParticipants(CircleUpdate&);
    void PlaceCircleParticipants(CircleUpdate&);
    void UpdateTaskTarget(PursuitTick& tick);
    void AdvanceTaskTimers(PursuitTick& tick);
    void SelectTaskFormation(PursuitTick& tick);
    void SurveyTaskVehicles(PursuitTick& tick);
    void UpdateTaskRoadblock(PursuitTick& tick);
    void UpdateTaskBust(PursuitTick& tick);
    void UpdateTaskBustProgressStep(PursuitTick& tick);
    void ApplyTaskBustOutcome(PursuitTick& tick, bool player);
    void FleeTaskVehicles();
    void UpdateTaskEvasion(PursuitTick& tick);
    friend struct PursuitAttachmentEntries;
    friend struct PursuitStatisticsEntries;
    friend struct PursuitCollisionEntries;
    void NotifyDamagedCopTarget(void* cop);
    void HandleSpikeHit(void* volatile& found);
    friend struct PursuitStateEntries;
    int RequestRoadblockArgument(unsigned& savedEcx);
    void* SelectRoadblockLeader();
    unsigned ComputeRoadblockChance(void* leader, unsigned char mode);
    unsigned FindActiveContingent(unsigned& end, unsigned& weight) const;
    unsigned* WriteDestroyedVehicleType(unsigned* const volatile& output,
                                        unsigned& key) const;
    void NotifyCopDestroyedArgument(void* const volatile& source);
    void ApplyDestroyedVehicleScore(void* source, void* record);
    void NotifyDestroyedVehicleTarget(void* source);
    void PublishDestroyedVehicleCount();
    unsigned long long AddPropertyDamage(unsigned amount);
    void AttachArgument(void* volatile& attachment);
    void DetachArgument(void* volatile& attachment);
    void AttachTargetVehicle(void* vehicle, void* speedControl,
                             void* volatile& attachment);
    void AttachGroundVehicle(void* vehicle, void* mind,
                             void* volatile& attachment);
    void SetAttachmentDelay(void* seat);
    bool MatchesHandoverTarget(void* attachment);
    void TransferVehicleTargets();
    void RemoveGroundVehicle(void* vehicle, void* volatile& attachment);
    void RefreshVehicleCounts();
    void SelectThresholdLeader(void* attributes, int budget);
    int SelectWeightedGroundSupport(void* attributes, int budget);
    struct VehicleCullArguments;
    struct VehicleCull;
    static void RunVehicleCull(AIPursuit*, const volatile VehicleCullArguments*);
    void CullVehiclesArgument(const volatile VehicleCullArguments&);
    void ConsiderCullVehicle(VehicleCull&, void*, const volatile VehicleCullArguments&);
    long double MeasureCullVehicle(void* vehicle);
    void ReleaseCullVehicles(VehicleCull&, int heldLimit);
    void CullContingent();
    void DismissGroundSupport();

public:
    unsigned char pad_0[0x48];
    IPursuitPrefix field_48;
    unsigned char pad_50[0x4];
    union { unsigned field_54; unsigned volatile pursuitTask; };
    union { unsigned field_58; unsigned volatile cooldownTask; };
    union { unsigned char pad_5c[0x4]; unsigned volatile vehicleStorageTable; };
    union { void** field_60; void** volatile vehicles; };
    union { unsigned char pad_64[0x4]; unsigned volatile vehicleCapacity; };
    union { unsigned field_68; unsigned volatile vehicleCount; };
    unsigned char pad_6c[0x50];
    union { void* field_bc; void* volatile target; };
    union { void* field_c0; void* volatile nearestRoadblockVehicle; };
    union { unsigned field_c4; float volatile roadblockDistance; };
    union { void* field_c8; void* volatile formationDefinition; };
    union { unsigned field_cc; void* volatile pendingAttachment; void* volatile activeRoadblock; };
    union { unsigned char pad_d0[0x10]; PursuitContingentStorage contingent; };
    union { int field_e0; int volatile damageAttributeIndex; };
    union { float field_e4; float volatile minimumHeat; };
    union { float field_e8; float volatile maximumHeat; };
    union { unsigned char pad_ec[0x4]; float volatile heatRangeThird; };
    union { unsigned char field_f0; unsigned char volatile statisticsEnabled; };
    unsigned char pad_f1[0x3];
    union { float field_f4; float volatile formationTightening; };
    union { float field_f8; float volatile formationElapsed; };
    union { float field_fc; float volatile roadblockElapsedTime; };
    union { unsigned char field_100; unsigned char volatile circleAssigned; };
    unsigned char pad_101[0x3];
    int volatile formationSelectionCounter;
    union { int field_108; int volatile formationKind; };
    union { unsigned field_10c; float volatile formationDelay; };
    union { float field_110; unsigned volatile heavySupportDelayBits; float volatile roadblockRequestDelay; };
    union { unsigned char pad_114[0x8]; unsigned volatile attachmentSettings[2]; float volatile supportCountdowns[2]; };
    union { unsigned char field_11c; unsigned char volatile cooldownTaskActive; };
    union { unsigned char field_11d; unsigned char volatile firstVehiclePending; };
    unsigned char pad_11e[0x2];
    union { int field_120; int volatile pursuitGateStartTick; };
    union { float field_124; float volatile bustProgress; };
    union { float field_128; float volatile bustProgressStep; };
    union { float field_12c; float volatile timeSinceBusted; };
    union { unsigned char field_130; unsigned char volatile primaryRoadblockGate; };
    union { unsigned char field_131; unsigned char volatile secondaryRoadblockGate; };
    unsigned char pad_132[0x2];
    union { float field_134; float volatile destructionResetDelay; unsigned volatile destructionResetDelayBits; };
    union { int field_138; unsigned volatile destructionStreak; };
    union { int field_13c; unsigned volatile destructionMultiplier; };
    union { unsigned field_140; unsigned volatile destroyedVehicleNameKey; };
    union { unsigned char pad_144[0x4]; unsigned volatile safehouseEntryBlendBits; float volatile cooldownProgress; };
    union { float field_148; float volatile cooldownRemaining; };
    union { unsigned char pad_14c[0x8]; float volatile cooldownTime; };
    union { int field_154; int volatile engagedVehicleCount; };
    union { float field_158; float volatile escapeBias; };
    union { unsigned char field_15c; unsigned char volatile groundSupportEnabled; };
    unsigned char pad_15d[0x3];
    float lastKnownLocation[3];
    union { float field_16c; float volatile hiddenTime; };
    union { float field_170; float volatile timeSinceSeen; };
    union { unsigned char field_174; unsigned char volatile bustedMeterDelayed; };
    unsigned char pad_175[0x3];
    union { float field_178; float volatile bustedMeterDelay; };
    union { unsigned field_17c; unsigned volatile attachmentLimit; };
    union { int field_180; unsigned volatile attachedVehicleCount; };
    union { int field_184; unsigned volatile destroyedVehicleCount; };
    unsigned char pad_188[0x4];
    union { int field_18c; int volatile engagementAllowance; };
    union { unsigned field_190; int volatile engagementBuffer; };
    union { int field_194; unsigned volatile withdrawnVehicleCount; };
    union { int field_198; unsigned volatile localVehicleCount; };
    unsigned field_19c;
    unsigned field_1a0;
    union { int field_1a4; unsigned volatile damagedCopCount; };
    union { int field_1a8; int volatile alternatingDelayThreshold; unsigned volatile requestedVehicleDemand; };
    union { int field_1ac; unsigned volatile crossVehicleState; };
    unsigned field_1b0;
    unsigned field_1b4;
    union { unsigned char field_1b8; unsigned char volatile alternateAttachmentDelay; };
    unsigned char pad_1b9[0x3];
    union { int field_1bc; unsigned volatile propertyDamageTotal; };
    union { int field_1c0; unsigned volatile propertyDamageCount; };
    unsigned field_1c4;
    unsigned field_1c8;
    union { unsigned field_1cc; unsigned volatile otherVehicleCount; };
    union { unsigned field_1d0; unsigned volatile specialVehicleCount; };
    union { int field_1d4; unsigned volatile participatingVehicleCount; };
    union { unsigned char field_1d8; unsigned char volatile roadblockChanceReady; };
    unsigned char pad_1d9[0x3];
    union { void* field_1dc; void* volatile heavySupportEntry; };
    union { void* field_1e0; void* volatile leaderSupportEntry; };
    unsigned char pad_1e4[0x6c];
    union { void* field_250; void* volatile selectedSupportVehicle; };
    union { int field_254; int volatile supportState; };
    union { float field_258; unsigned volatile supportRetryBits; float volatile supportRetryTime; };
    union { unsigned char field_25c; unsigned char volatile leaderThresholdSeen; };
    unsigned char pad_25d[0x3];
    union { int field_260; unsigned volatile pursuitEndReason; };
    union { float field_264; float volatile withdrawalCountdown; };
    union { float field_268; float volatile nearestVehicleDistance; };
    union { unsigned field_26c; unsigned volatile targetPositionX; float volatile jerkPositionX; };
    union { unsigned field_270; unsigned volatile targetPositionY; float volatile jerkPositionY; };
    union { unsigned field_274; unsigned volatile targetPositionZ; float volatile jerkPositionZ; };
    union { float field_278; float volatile jerkDistance; };
    union { float field_27c; float volatile jerkLevel; };
    union { unsigned char field_280; unsigned char volatile circleThresholdOverride; };
    unsigned char pad_281[0x3];
    union { int field_284; int volatile roadblockAttachmentCount; };
    union { unsigned char field_288; unsigned char volatile safehouseEntryRequested; };
    unsigned char pad_289[0x3];
};
static_assert(offsetof(AIPursuit, field_48) == 0x48);
static_assert(offsetof(AIPursuit, field_54) == 0x54);
static_assert(offsetof(AIPursuit, field_58) == 0x58);
static_assert(offsetof(AIPursuit, vehicleStorageTable) == 0x5c);
static_assert(offsetof(AIPursuit, field_60) == 0x60);
static_assert(offsetof(AIPursuit, vehicleCapacity) == 0x64);
static_assert(offsetof(AIPursuit, field_68) == 0x68);
static_assert(offsetof(AIPursuit, field_bc) == 0xbc);
static_assert(offsetof(AIPursuit, field_c0) == 0xc0);
static_assert(offsetof(AIPursuit, field_c4) == 0xc4);
static_assert(offsetof(AIPursuit, field_c8) == 0xc8);
static_assert(offsetof(AIPursuit, field_cc) == 0xcc);
static_assert(offsetof(AIPursuit, contingent) == 0xd0);
static_assert(offsetof(AIPursuit, field_e0) == 0xe0);
static_assert(offsetof(AIPursuit, field_e4) == 0xe4);
static_assert(offsetof(AIPursuit, field_e8) == 0xe8);
static_assert(offsetof(AIPursuit, heatRangeThird) == 0xec);
static_assert(offsetof(AIPursuit, field_f0) == 0xf0);
static_assert(offsetof(AIPursuit, field_f4) == 0xf4);
static_assert(offsetof(AIPursuit, field_f8) == 0xf8);
static_assert(offsetof(AIPursuit, field_fc) == 0xfc);
static_assert(offsetof(AIPursuit, field_100) == 0x100);
static_assert(offsetof(AIPursuit, field_108) == 0x108);
static_assert(offsetof(AIPursuit, field_10c) == 0x10c);
static_assert(offsetof(AIPursuit, field_110) == 0x110);
static_assert(offsetof(AIPursuit, field_11c) == 0x11c);
static_assert(offsetof(AIPursuit, field_11d) == 0x11d);
static_assert(offsetof(AIPursuit, field_120) == 0x120);
static_assert(offsetof(AIPursuit, field_124) == 0x124);
static_assert(offsetof(AIPursuit, field_128) == 0x128);
static_assert(offsetof(AIPursuit, field_12c) == 0x12c);
static_assert(offsetof(AIPursuit, field_130) == 0x130);
static_assert(offsetof(AIPursuit, field_131) == 0x131);
static_assert(offsetof(AIPursuit, field_134) == 0x134);
static_assert(offsetof(AIPursuit, field_138) == 0x138);
static_assert(offsetof(AIPursuit, field_13c) == 0x13c);
static_assert(offsetof(AIPursuit, field_140) == 0x140);
static_assert(offsetof(AIPursuit, safehouseEntryBlendBits) == 0x144);
static_assert(offsetof(AIPursuit, field_148) == 0x148);
static_assert(offsetof(AIPursuit, cooldownTime) == 0x14c);
static_assert(offsetof(AIPursuit, field_154) == 0x154);
static_assert(offsetof(AIPursuit, field_158) == 0x158);
static_assert(offsetof(AIPursuit, field_15c) == 0x15c);
static_assert(offsetof(AIPursuit, lastKnownLocation) == 0x160);
static_assert(offsetof(AIPursuit, field_16c) == 0x16c);
static_assert(offsetof(AIPursuit, field_170) == 0x170);
static_assert(offsetof(AIPursuit, field_174) == 0x174);
static_assert(offsetof(AIPursuit, field_178) == 0x178);
static_assert(offsetof(AIPursuit, field_17c) == 0x17c);
static_assert(offsetof(AIPursuit, field_180) == 0x180);
static_assert(offsetof(AIPursuit, field_184) == 0x184);
static_assert(offsetof(AIPursuit, field_18c) == 0x18c);
static_assert(offsetof(AIPursuit, field_190) == 0x190);
static_assert(offsetof(AIPursuit, field_194) == 0x194);
static_assert(offsetof(AIPursuit, field_198) == 0x198);
static_assert(offsetof(AIPursuit, field_19c) == 0x19c);
static_assert(offsetof(AIPursuit, field_1a0) == 0x1a0);
static_assert(offsetof(AIPursuit, field_1a4) == 0x1a4);
static_assert(offsetof(AIPursuit, damagedCopCount) == 0x1a4);
static_assert(offsetof(AIPursuit, field_1a8) == 0x1a8);
static_assert(offsetof(AIPursuit, field_1ac) == 0x1ac);
static_assert(offsetof(AIPursuit, field_1b0) == 0x1b0);
static_assert(offsetof(AIPursuit, field_1b4) == 0x1b4);
static_assert(offsetof(AIPursuit, field_1b8) == 0x1b8);
static_assert(offsetof(AIPursuit, field_1bc) == 0x1bc);
static_assert(offsetof(AIPursuit, field_1c0) == 0x1c0);
static_assert(offsetof(AIPursuit, field_1c4) == 0x1c4);
static_assert(offsetof(AIPursuit, field_1c8) == 0x1c8);
static_assert(offsetof(AIPursuit, field_1cc) == 0x1cc);
static_assert(offsetof(AIPursuit, field_1d0) == 0x1d0);
static_assert(offsetof(AIPursuit, field_1d4) == 0x1d4);
static_assert(offsetof(AIPursuit, field_1d8) == 0x1d8);
static_assert(offsetof(AIPursuit, field_1dc) == 0x1dc);
static_assert(offsetof(AIPursuit, field_1e0) == 0x1e0);
static_assert(offsetof(AIPursuit, field_250) == 0x250);
static_assert(offsetof(AIPursuit, field_254) == 0x254);
static_assert(offsetof(AIPursuit, field_258) == 0x258);
static_assert(offsetof(AIPursuit, field_25c) == 0x25c);
static_assert(offsetof(AIPursuit, field_260) == 0x260);
static_assert(offsetof(AIPursuit, field_264) == 0x264);
static_assert(offsetof(AIPursuit, field_268) == 0x268);
static_assert(offsetof(AIPursuit, field_26c) == 0x26c);
static_assert(offsetof(AIPursuit, field_270) == 0x270);
static_assert(offsetof(AIPursuit, field_274) == 0x274);
static_assert(offsetof(AIPursuit, field_278) == 0x278);
static_assert(offsetof(AIPursuit, field_27c) == 0x27c);
static_assert(offsetof(AIPursuit, field_280) == 0x280);
static_assert(offsetof(AIPursuit, field_284) == 0x284);
static_assert(offsetof(AIPursuit, field_288) == 0x288);
static_assert(offsetof(AIPursuit, pursuitTask) == 0x54);
static_assert(offsetof(AIPursuit, cooldownTask) == 0x58);
static_assert(offsetof(AIPursuit, formationSelectionCounter) == 0x104);
static_assert(offsetof(AIPursuit, formationKind) == 0x108);
static_assert(offsetof(AIPursuit, formationDelay) == 0x10c);
static_assert(offsetof(AIPursuit, supportCountdowns) == 0x114);
static_assert(offsetof(AIPursuit, cooldownTaskActive) == 0x11c);
static_assert(offsetof(AIPursuit, pursuitGateStartTick) == 0x120);
static_assert(offsetof(AIPursuit, bustProgress) == 0x124);
static_assert(offsetof(AIPursuit, bustProgressStep) == 0x128);
static_assert(offsetof(AIPursuit, timeSinceBusted) == 0x12c);
static_assert(offsetof(AIPursuit, cooldownProgress) == 0x144);
static_assert(offsetof(AIPursuit, cooldownRemaining) == 0x148);
static_assert(offsetof(AIPursuit, engagedVehicleCount) == 0x154);
static_assert(offsetof(AIPursuit, escapeBias) == 0x158);
static_assert(offsetof(AIPursuit, hiddenTime) == 0x16c);
static_assert(offsetof(AIPursuit, timeSinceSeen) == 0x170);
static_assert(offsetof(AIPursuit, engagementAllowance) == 0x18c);
static_assert(offsetof(AIPursuit, engagementBuffer) == 0x190);
static_assert(offsetof(AIPursuit, withdrawalCountdown) == 0x264);
static_assert(offsetof(AIPursuit, nearestVehicleDistance) == 0x268);
static_assert(offsetof(AIPursuit, roadblockAttachmentCount) == 0x284);
static_assert(sizeof(AIPursuit) == 0x28c);

// Native table entries receive the IPursuit address point, not the object base.
void NFS_THISCALL PursuitNotifyCopDamaged(IPursuitPrefix* self, void* cop);
void NFS_THISCALL PursuitSpikesHit(IPursuitPrefix* self, void* hit);

}  // namespace nfs::ai

static_assert(offsetof(nfs::ai::AIPursuit, jerkPositionX) == 0x26c);
static_assert(offsetof(nfs::ai::AIPursuit, jerkPositionY) == 0x270);
static_assert(offsetof(nfs::ai::AIPursuit, jerkPositionZ) == 0x274);
static_assert(offsetof(nfs::ai::AIPursuit, jerkDistance) == 0x278);
static_assert(offsetof(nfs::ai::AIPursuit, jerkLevel) == 0x27c);
