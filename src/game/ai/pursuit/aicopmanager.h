#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::message { struct ActionQueue; }

namespace nfs::ai {
namespace cop { struct Links; struct SupportAssignment; struct SpawnPositionArguments; struct SupportDeploymentArguments; struct NamedSpawnArguments; struct PlacementArguments; struct EvadedArguments; struct HeatLevelArguments; struct VehicleRemoval; struct VehicleTable; }
// Manager-owned request/vehicle rings share the established three-word view.
// The same view is borrowed for the manager's temporary NodeList snapshots.
struct __attribute__((may_alias)) CopRequestRing {
    unsigned allocator;
    cop::Links* head;
    int count;

    void DestroySpawnStorage();
    void DestroyBreakerStorage();
    void DestroyPursuitStorage();
    void DestroyRoadblockStorage();

private:
    void ReleaseStorage(unsigned clearEntry, unsigned nodeBytes);
};
static_assert(sizeof(CopRequestRing) == 12);
static_assert(offsetof(CopRequestRing, head) == 4);
static_assert(offsetof(CopRequestRing, count) == 8);

// AICopManager, counted from the start of the object. The destructor
// 0x00430AF0 stores its tables at +0x00 (0x00891978), +0x08 (0x00891970),
// +0x2C (0x0089195C), +0x38 (0x00891940), +0x48 (0x0089193C), +0x54
// (0x00891900) and +0x5C (0x008918F0). Bodies reached through a secondary
// table get that subobject as `this` and step back to the start: 0x00411070,
// 0x00411410, 0x00426D10, 0x0042EBF0, 0x0043A200 (+0x54), 0x0042E570
// (+0x38), 0x004062B0 (+0x5C); likewise 0x00426C10 and 0x00426C90 (+0x54,
// slots of 0x00891900) and 0x00439CF0 (+0x38, a slot of 0x00891940). The
// rest -- 0x00406450, 0x0041ECD0, 0x00426740, 0x004269A0, 0x00426D50,
// 0x004314C0, 0x00439EE0, 0x0043E8D0 -- get the start itself (0x0043EF00
// calls them with `lea esi,[edi-0x8]`); so do 0x00426850, 0x0042E8D0,
// 0x0041F2E0, 0x0041F650, 0x00430D90, 0x00410E70, 0x00426610, 0x0043DD30
// and 0x0041F130 (their callers pass the start in ecx).
// The word at +0xD0 is also read as a signed count by 0x0043A200, which
// keeps At<int> for it; the word at +0x2C is written as a table by the
// destructor and read as a pointer elsewhere, and the destructor keeps
// At<unsigned> for it. Ring counts retain their signed physical word;
// the complete allocation size is not established by this prefix.
struct AICopManager {
    static const char* NativeTypeName();
    static void NFS_THISCALL SetPursuitFlagB4(unsigned* pursuitTable);
    // Native pursuit-manager address point is this+0x54. Replies retain high24.
    static unsigned NFS_THISCALL PlayerPursuitActiveEntry(void*)
        __attribute__((naked, noipa));
    static unsigned NFS_THISCALL CanStartPursuitEntry(void*, unsigned requested)
        __attribute__((naked, noipa));
    static void NFS_THISCALL ForcePursuitMessage(AICopManager*, const void*)
        __attribute__((naked, noipa));
    static AICopManager* NFS_THISCALL Delete(AICopManager* self, unsigned flags);
    AICopManager* Initialize();
    void Destroy();
    bool OnTask(void* task, float elapsed);
    bool OnTaskArgument(void* task, const volatile float& elapsed);
    unsigned DrainRecorder();
    // No public words; ECX is also the native discarded-action scratch reply.
    static unsigned NFS_THISCALL DrainRecorderEntry(AICopManager*)
        __attribute__((naked, noipa));
    static unsigned OnCacheVehicleRemoved(AICopManager*, void* vehicle)
        __attribute__((noipa, force_align_arg_pointer));
    // Native cache-listener address point is this+0x5c; full EAX, RET4.
    static unsigned NFS_THISCALL OnCacheVehicleRemovedEntry(void*, void*)
        __attribute__((naked, noipa));
    static unsigned NFS_STDCALL SetCopsEnabledMessage(const void*)
        __attribute__((noipa, force_align_arg_pointer));
    static void NFS_THISCALL OnDetachedEntry(void* attachmentAddress, void* leaving);
    void SpawnBehindTarget(void* target, void* vehicle);
    void UpdateSpawnRequests();
    unsigned char SpawnPatrol();
    unsigned char CreateRoadblock(void* pursuit, void* cars);
    void UpdateSupport(void* pursuit);
    unsigned PrepareLeaderSupport(cop::SupportAssignment&);
    unsigned PrepareLeaderSupportArgument(cop::SupportAssignment* const volatile&);
    unsigned FillSupportRequest(cop::SupportAssignment&);
    unsigned FillSupportRequestArgument(cop::SupportAssignment* const volatile&);
    unsigned char DeployHeavySupport(void* target, cop::SupportAssignment&);
    unsigned char DeployLeaderSupport(void* target, cop::SupportAssignment&);
    unsigned char DeployHeavySupportArgument(cop::SupportDeploymentArguments&);
    unsigned char DeployLeaderSupportArgument(cop::SupportDeploymentArguments&);
    unsigned char FindPursuitSpawnPosition(void* target, float* spot, float* heading, unsigned distanceWord);
    unsigned char FindPursuitSpawnPositionArgument(cop::SpawnPositionArguments&);
    void* FindOrCreatePursuitActivity(void* target);
    unsigned char SpawnPursuitHelicopter(void* pursuit);
    unsigned char SpawnPursuitHelicopterArgument(void* const volatile& pursuit);
    unsigned ReportPursuitEvadedArgument(cop::EvadedArguments&);
    void PublishPursuitOutcome(void* subject);
    void PublishPursuitOutcomeArgument(void* volatile& subject);
    void ResetForRestart(unsigned empty);
    void ResetForRestartArgument(const volatile unsigned& empty);
    void SetCopLockout(unsigned char on);
    void UpdateCopPriorities(unsigned wanted);
    void UpdateCopPrioritiesArgument(volatile unsigned& wanted);
    void UpdatePatrols();
    void UpdatePursuits();
    void UpdateRoadblocks();
    void ApplyBreakerZones();
    void PursueAtHeatLevel(int level);
    void PursueAtHeatLevelArgument(cop::HeatLevelArguments&);
    void* FindAvailableVehicle(const char* name);
    static void* NFS_THISCALL AcquireVehicle(AICopManager* self, unsigned wanted,
                                            unsigned char filtered);
    bool SpawnVehicleByName(void* pursuit, const char* name);
    unsigned SpawnVehicleByNameArgument(cop::NamedSpawnArguments&);
    bool PlaceVehicleInPursuit(void* pursuit, void* vehicle);
    unsigned PlaceVehicleInPursuitArgument(cop::PlacementArguments&);
    unsigned char SpawnPursuitVehicle(void* pursuit);
    unsigned SpawnPursuitVehicleArgument(void* const volatile& pursuit);
    bool TrySpawnRequest(void* request);
    void EnqueueSpawn(const void* at, const void* toward, const char* name, int first, int second);
    void EnqueueBreaker(void* message);
    unsigned RemoveVehicle(void* vehicle);
    void* UnspawnFurthestCop(unsigned kind);
    static void* NFS_THISCALL UnspawnFurthestCopEntry(AICopManager*, unsigned)
        __attribute__((naked, noipa));
    unsigned char SpawnCopCarNow(void* subject);
    unsigned SpawnCopCarNowArgument(void* const volatile& subject);

private:
    static unsigned DrainRecorderBorrowed(AICopManager*, void* volatile& action)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned QueryPlayerPursuit(AICopManager*)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned CheckPursuitStart(AICopManager*, const volatile unsigned*, unsigned)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned long long ReadForcePursuitMessage(AICopManager*, const volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    struct VehicleAcquisition;
    bool CanAcquireVehicle();
    void ReadAcquisitionFilter(VehicleAcquisition&);
    bool FindCachedAcquisition(VehicleAcquisition&);
    void* SpawnAcquisitionFallback(const VehicleAcquisition&);
    struct SpawnRequestPlacement;
    bool AcquireSpawnRequestVehicle(SpawnRequestPlacement&);
    void PlaceSpawnRequestVehicle(SpawnRequestPlacement&);
    void RecoverSpawnRequestVehicle(SpawnRequestPlacement&);
    void AssignSpawnRequestRole(SpawnRequestPlacement&);
    static void RunSpawnRequestRecovery(void*);
    static void ReleaseSpawnRequestRoad(void*);
    static void RunDetached(AICopManager*, void* volatile&, void* volatile&);
    void OnDetachedArgument(void* volatile& leaving, void* volatile& searchResult);
    void DetachCachedVehicle(void* face);
    void DetachPursuitMembership(void* unit);
    void DetachRoadblockMembership(void* volatile& wanted, void* volatile& searchResult);
    void ForgetDetachedWatcher(void* leaving);
    friend struct cop::VehicleRemoval;
    void* DetachVehicleFromPursuit(void* vehicle, const cop::VehicleTable* table);
    unsigned* ResetDetachedVehicle(void* vehicle, void* originalAi,
                                   const cop::VehicleTable* keyTable);
    static void* UnspawnFurthestCopIncoming(AICopManager*, const volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    void* SelectFurthestCop(const volatile unsigned& kind);
    void NotifyUnspawnedCop(void* chosen);
    struct VehicleSpawn;
    void ReadPursuitSpawnReach(VehicleSpawn&);
    bool AcquirePursuitVehicle(VehicleSpawn&);
    unsigned PlacePursuitVehicle(VehicleSpawn&);
    unsigned RecoverPursuitSpawn(VehicleSpawn&);
    struct Restart;
    struct Lockout;
    struct CopPriority;
    void RestoreRestartDelayAndSpeech(Restart&);
    void DetachRestartRoadblocks(Restart&);
    void DetachRestartPursuits(Restart&);
    void DeactivateRestartVehicles(Restart&);
    void ReleaseRestartCache();
    void** RestartCacheEnd() const;
    static void RunRestart(void*);
    static void ReleaseRestartPart(void*);
    static void UnwindRestart(void*);
    static void ReadLockoutDelay(void*);
    static void UnwindLockoutDelay(void*);
    void ReadPriorityView(CopPriority&);
    void ChooseCopToRelease(CopPriority&);
    void* FindPriorityCop(CopPriority&);
    void RetirePriorityCop(CopPriority&, void*);
    void* FindTrackedPursuit(void* target);
    void* CreatePursuitActivity(void* target);
    struct HelicopterPlacement;
    void ChooseHelicopterPosition(HelicopterPlacement&);
    void PlaceHelicopter(HelicopterPlacement&);
    static void RunHelicopterPlacement(void*);
    static void UnwindHelicopterPlacement(void*);
    struct PursuitOutcome;
    bool ResolvePursuitOutcome(PursuitOutcome&);
    void RecordPursuitOutcome(PursuitOutcome&);
    void NotifyPursuitOutcome(PursuitOutcome&);
    struct SpawnPosition;
    struct SupportDeployment;
    bool FindSupportPositions(SupportDeployment&);
    void ActivateSupportVehicles(SupportDeployment&);
    bool SeatSpawnNavigator(SpawnPosition&);
    bool CheckSpawnPosition(SpawnPosition&);
    static void RunSpawnPosition(void*);
    static void UnwindSpawnPosition(void*);
    struct RoadblockCreation;
    bool FindRoadblockSite(RoadblockCreation&);
    void GatherRoadblockCars(RoadblockCreation&);
    bool ChooseRoadblockLayout(RoadblockCreation&);
    void PlaceRoadblock(RoadblockCreation&);
    void PlaceRoadblockParts(RoadblockCreation&);
    static void RunRoadblockCreation(void*);
    static void UnwindRoadblockCreation(void*);
    static void ReleaseRoadblockPart(void*);
    enum class PatrolVerdict { Next, Unspawn, Select };
    int DesiredPatrolCount();
    int CountPatrols();
    PatrolVerdict JudgePatrol(void* vehicle);
    void UnspawnPatrol(void* vehicle);
    static void InitializePatrolGoal(void*);
    static void ResetPatrolGoalGuard(void*);
    struct PursuitUpdate;
    struct RoadblockUpdate;
    static bool MayTrackPursuitStatistics();
    void* SurveyPursuitVehicles();
    void AdvancePursuits(PursuitUpdate&);
    void DetachFinishedPursuits(PursuitUpdate&);
    void DetachPursuitVehicles(void* pursuit);
    void RequestRoadblock(void* pursuit, void* chosen);
    void ReparentPursuit(void* pivot);
    void InspectRoadblock(void* roadblock);
    void ReportRoadblockDodge(void* roadblock, void* owner);
    static void RunPursuitUpdate(void*);
    static void UnwindPursuitUpdate(void*);
    static void RunRoadblockUpdate(void*);
    static void UnwindRoadblockUpdate(void*);
    struct Lifetime;
    static void InitializeParts(void* payload);
    static void InitializeInterfaces(Lifetime& lifetime);
    static void InitializeVehicleStorage(Lifetime& lifetime);
    static void AttachSoundController(Lifetime& lifetime);
    static void SubscribeManagerMessages(Lifetime& lifetime);
    static void PrepareRuntimeTracking(Lifetime& lifetime);
    static void ConfigureVehicleLimits(Lifetime& lifetime);
    static void InitializeRecorder(Lifetime& lifetime);
    static void DestroyParts(void* payload);
    static void ReleasePart(void* payload);
    static void UnwindParts(void* payload);
public:
    unsigned field_0;
    unsigned char pad_4[0x4];
    unsigned field_8;
    unsigned char pad_c[0x20];
    void* field_2c;
    unsigned char pad_30[0x8];
    unsigned field_38;
    unsigned char pad_3c[0xc];
    unsigned field_48;
    float spawnDistance;
    float spawnReach;
    unsigned field_54;
    void* field_58;
    unsigned field_5c;
    void* field_60;
    unsigned unk_64;
    union { CopRequestRing spawnRequests; struct { unsigned unk_68; unsigned char* field_6c; int field_70; }; };
    CopRequestRing breakerZones;
    union { void* field_80; void* updateTask; };
    int maximumCars;
    int maximumHelicopters;
    int field_8c;
    unsigned field_90;
    union { int field_94; int activeCars; };
    union { int field_98; int wantedCars; };
    union { int field_9c; int activeHelicopters; };
    int wantedHelicopters;
    union {
        int field_a4;
        volatile unsigned evadedPursuitCount;
    };
    union { unsigned field_a8; unsigned destroyedCars; };
    union { unsigned field_ac; float refreshCountdown; };
    union { float field_b0; float spawnCooldown; };
    unsigned char field_b4;
    unsigned char unk_b5[3];
    union { unsigned field_b8; int roadblockPriority; };
    union { void* field_bc; void* roadblockCandidate; };
    union { void* field_c0; void* patrolCandidate; unsigned spawnedThisUpdate; };
    unsigned cacheTable;
    union { void** field_c8; void** cachedVehicles; };
    int field_cc;
    union { unsigned field_d0; unsigned cachedVehicleCount; };
    unsigned char pad_d4[0x50];
    union { CopRequestRing pursuits; struct { unsigned unk_124; void* field_128; unsigned field_12c; }; };
    union { CopRequestRing roadblocks; struct { unsigned unk_130; void* field_134; unsigned unk_138; }; };
    union { void* field_13c; message::ActionQueue* volatile recorder; };
    void* field_140;
    unsigned field_144;
    unsigned subscriptions[5];
};
static_assert(offsetof(AICopManager, spawnRequests) == 0x68);
static_assert(offsetof(AICopManager, breakerZones) == 0x74);
static_assert(offsetof(AICopManager, pursuits) == 0x124);
static_assert(offsetof(AICopManager, roadblocks) == 0x130);
static_assert(offsetof(AICopManager, subscriptions) == 0x148);
static_assert(offsetof(AICopManager, field_0) == 0x0);
static_assert(offsetof(AICopManager, field_8) == 0x8);
static_assert(offsetof(AICopManager, field_2c) == 0x2c);
static_assert(offsetof(AICopManager, field_38) == 0x38);
static_assert(offsetof(AICopManager, field_48) == 0x48);
static_assert(offsetof(AICopManager, field_54) == 0x54);
static_assert(offsetof(AICopManager, field_58) == 0x58);
static_assert(offsetof(AICopManager, field_5c) == 0x5c);
static_assert(offsetof(AICopManager, field_60) == 0x60);
static_assert(offsetof(AICopManager, field_6c) == 0x6c);
static_assert(offsetof(AICopManager, field_80) == 0x80);
static_assert(offsetof(AICopManager, field_8c) == 0x8c);
static_assert(offsetof(AICopManager, field_94) == 0x94);
static_assert(offsetof(AICopManager, field_98) == 0x98);
static_assert(offsetof(AICopManager, field_9c) == 0x9c);
static_assert(offsetof(AICopManager, field_a4) == 0xa4);
static_assert(offsetof(AICopManager, field_ac) == 0xac);
static_assert(offsetof(AICopManager, field_b0) == 0xb0);
static_assert(offsetof(AICopManager, field_b4) == 0xb4);
static_assert(offsetof(AICopManager, field_bc) == 0xbc);
static_assert(offsetof(AICopManager, field_c0) == 0xc0);
static_assert(offsetof(AICopManager, field_c8) == 0xc8);
static_assert(offsetof(AICopManager, field_cc) == 0xcc);
static_assert(offsetof(AICopManager, field_d0) == 0xd0);
static_assert(offsetof(AICopManager, field_128) == 0x128);
static_assert(offsetof(AICopManager, field_12c) == 0x12c);
static_assert(offsetof(AICopManager, field_134) == 0x134);
static_assert(offsetof(AICopManager, field_13c) == 0x13c);
static_assert(offsetof(AICopManager, recorder) == 0x13c);
static_assert(offsetof(AICopManager, field_140) == 0x140);

}  // namespace nfs::ai
