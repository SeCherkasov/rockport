#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/sim/activity.h"
#include "game/sim/vehicle_cache_interface.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/containers/linked_list.h"

namespace nfs::attrib {
struct CollectionHandle;
}

namespace nfs::message { struct ActionQueue; }
namespace nfs::world { struct WRoadNav; }

namespace nfs::ai {

struct TrafficPatternName { unsigned hash; unsigned collection; };
struct TrafficPatternCatalog {
    unsigned unk_allocator;
    TrafficPatternName* volatile first;
    TrafficPatternName* volatile last;
    TrafficPatternName* volatile end;
};
static_assert(sizeof(TrafficPatternName) == 8);
static_assert(sizeof(TrafficPatternCatalog) == 16);
static_assert(offsetof(TrafficPatternCatalog, first) == 4);

struct TrafficPopulationNode {
    TrafficPopulationNode* volatile next;
    TrafficPopulationNode* volatile previous;
    void* volatile vehicle;
};
static_assert(sizeof(TrafficPopulationNode) == 12);
static_assert(offsetof(TrafficPopulationNode, previous) == 4);
static_assert(offsetof(TrafficPopulationNode, vehicle) == 8);

// Eight-byte population view of the full twenty-byte ownedPattern below.
// Its collection word is independently read by the population stages.
struct TrafficPopulationPatternHandle {
    unsigned unk_0;
    void* volatile collection;
};
static_assert(sizeof(TrafficPopulationPatternHandle) == 8);
static_assert(offsetof(TrafficPopulationPatternHandle, collection) == 4);

// AITrafficManager, as its methods read it. Offsets are from the bodies at
// 0x00426500, 0x0042E3C0, 0x004307C0, 0x00432E90, 0x00439A10; the size is
// known from the constructor/factory 0x004418D0/0x00441BE0 (0x3B4 bytes).
// The fields at +0x98 are from the bodies at 0x0042E3C0, found through the
// tables its constructor stores.
// +0x60 (spawn cursor) and the vehicle ring at +0x94 are from 0x00426230,
// 0x0041EBD0 and 0x00426380; +0x8C is cleared by 0x00426380.
struct AITrafficManager {
    static const char* NativeTypeName();
    union {
      struct {
    unsigned field_0;
    unsigned char pad_4[0x4];
    unsigned field_8;
    unsigned char pad_c[0x20];
    unsigned field_2c;
    unsigned char pad_30[0x8];
    unsigned field_38;
    unsigned char pad_3c[0xc];
      };
      sim::SimActivity activity;
    };
    union {
        struct { unsigned field_48; void* field_4c; };
        sim::RegisteredInterface populationListener;
    };
    union {
        struct { unsigned field_50; void* field_54; };
        sim::VehicleCacheInterface vehicleCache;
    };
    unsigned char pad_58[0x4];
    union { void* field_5c; void* volatile populationTask; };
    unsigned field_60;
    union { unsigned char pad_64[0x28]; volatile float populationBudgets[10]; };
    union { unsigned field_8c; volatile float populationRetryTimer; };
    union {
      struct {
    unsigned char pad_90[0x4];
    union { void* field_94; TrafficPopulationNode* volatile populationVehicles; };
    union { int field_98; volatile unsigned populationVehicleCount; };
      };
      containers::NodeList ownedPopulationVehicles;
    };
    union { void* field_9c; message::ActionQueue* volatile populationQueue; };
    union {
        struct { unsigned char pad_a0[0xc]; void* field_ac; unsigned char pad_b0[0x2ac]; };
        struct { unsigned unk_a0; TrafficPatternCatalog patternCatalog;
                 unsigned char unk_populationSpawnNavigation[0x2a8]; };
    };
    void* field_35c;
    unsigned char pad_360[0x3c];
    union { unsigned field_39c; volatile float populationPatternTimer; };
    union {
        struct {
            unsigned char pad_3a0[0x4];
            union { void* field_3a4; void* volatile populationPattern; };
        };
        TrafficPopulationPatternHandle populationPatternHandle;
        attrib::CollectionHandle ownedPattern;
    };

    static AITrafficManager* NFS_THISCALL Construct(AITrafficManager* self,
        unsigned, unsigned, unsigned, unsigned);
    static void NFS_THISCALL Destroy(AITrafficManager* self);
    static void* __attribute__((naked, noipa)) NFS_THISCALL Delete(
        AITrafficManager* self, unsigned flags);
    static void* __attribute__((naked, noipa)) Create(unsigned, unsigned, unsigned);

    static void __attribute__((naked)) NFS_THISCALL SetTrafficPattern(
        AITrafficManager* self, unsigned collectionKey);
    static unsigned __attribute__((naked)) NFS_THISCALL NextSpawn(
        AITrafficManager* self);
    static int NFS_THISCALL NeedsTraffic(AITrafficManager* self);
    static void* __attribute__((naked)) NFS_THISCALL FindOrCreateTrafficVehicle(
        AITrafficManager* self, unsigned model, unsigned create);
    static void __attribute__((naked, noipa)) NFS_THISCALL FlushTrafficListener(
        void* listener, unsigned flags);
    static unsigned* __attribute__((naked, noipa)) CountTrafficPopulation(
        unsigned* output, void* first, void* last, unsigned key,
        unsigned flags, unsigned count);
    static long double PopulationDensity();
    static int NFS_THISCALL ChoosePopulationPattern(AITrafficManager* self);
    static unsigned char NFS_THISCALL SpawnPopulationVehicle(AITrafficManager* self);
    static bool NFS_THISCALL FindSpawnPoint(AITrafficManager*, world::WRoadNav*);
    // 404F20: AL permission with high24 from the last physical reply/address.
    static unsigned MayUseSpawnPoint(world::WRoadNav* navigation);
    static unsigned NFS_STDCALL MayUseSpawnPointEntry(world::WRoadNav*)
        __attribute__((naked, noipa));
    static unsigned char __attribute__((naked, noipa)) NFS_THISCALL
        IsSpawnPointOccupied(AITrafficManager*, const float*);
    static void NFS_THISCALL OnPopulationVehicleDetached(void* listener, void* vehicle);
    static void __attribute__((naked, noipa)) NFS_THISCALL UpdatePopulation(
        AITrafficManager* self, float elapsed);

private:
    struct SpawnPolicyArguments;
    static unsigned ReadSpawnPolicyArgument(const SpawnPolicyArguments*)
        __attribute__((noipa, force_align_arg_pointer));
    struct Lifetime;
    static void ConstructLifetime(void*);
    static void DestroyLifetime(void*);
    static void ReleaseLifetime(void*);
    static void ReleaseLifetimeCredit(void*);
    static void* DeleteArgument(AITrafficManager*, const volatile unsigned*);
    static void* CreateArguments(const volatile unsigned*);
    void PublishPopulationTables();
    void RegisterPopulationListener();
    void RegisterPopulationTask();
    void AllocatePopulationQueue(Lifetime&);
    void BuildPopulationPatternCatalog(Lifetime&);
    void ClearPopulationPatternCatalog();
    void ReleasePopulationRing();

    struct PatternChange;
    static void SetTrafficPatternArguments(AITrafficManager* self,
                                           volatile unsigned* keyCell);
    static unsigned NextSpawnArguments(AITrafficManager* self,
                                       volatile unsigned* filterCell,
                                       volatile unsigned* populationResult);
    static void ChangeTrafficPattern(void* payload);
    static void ReleasePatternChange(void* payload);
    attrib::CollectionHandle* TrafficPatternHandle();
    void ClearTrafficWeights();
    void DrawTrafficWeights(volatile unsigned* destinationCell);
    unsigned SelectTrafficSpawn(volatile unsigned* filterCell,
                                volatile unsigned* populationResult);
    static void* FindOrCreateTrafficVehicleArguments(
        AITrafficManager* self, volatile unsigned* arguments);
    static unsigned* CountTrafficPopulationArguments(volatile unsigned* arguments);
    void* FindAvailableTrafficVehicle(unsigned model);
    void* CreateTrafficVehicle(unsigned model);
    static void FlushTrafficArguments(AITrafficManager*, volatile unsigned* flagsCell);
    void FlushTraffic(unsigned char release, volatile unsigned* patternHandleCell);
    void NotifyTrafficVehicles(unsigned char release);
    void ReleaseTrafficVehicleNodes();
    void RerollTrafficWeights(volatile unsigned* patternHandleCell);
    static void UpdatePopulationArgument(AITrafficManager* self,
                                          const volatile float* elapsed);
    void AccumulatePopulationBudgets(const volatile float& elapsed, unsigned density);
    void RetireInvalidPopulation(unsigned density);
    bool SelectRacePopulationPattern();
    void SelectObserverPopulationPattern();
    void* AcquirePopulationVehicle();
    struct SpawnCandidate;
    void OrderSpawnCandidates();
    void PrepareSpawnCandidate(SpawnCandidate&);
    bool AcceptSpawnCandidate(world::WRoadNav*, SpawnCandidate&);
    struct SpawnOccupancy;
    static unsigned char __attribute__((noipa, force_align_arg_pointer))
        IsSpawnPointOccupiedArgument(AITrafficManager*, volatile unsigned*);
    static bool HasTrafficAtSpawnPoint(const float*, SpawnOccupancy&);
    static bool HasVehicleAtSpawnPoint(const float*);
    struct PopulationActivation;
    void* PlacePopulationVehicle(void* vehicle);
    void ActivatePopulationVehicle(void* vehicle, void* navigation,
                                     PopulationActivation& activation);
    void ApplyPopulationSpeed(void* vehicle, PopulationActivation& activation);
    void PublishPopulationSpeed(void* vehicle, PopulationActivation& activation);
    void ResetPopulationModelTimers(void* vehicle, PopulationActivation& activation);
};

static_assert(offsetof(AITrafficManager, field_0) == 0x0);
static_assert(offsetof(AITrafficManager, field_8) == 0x8);
static_assert(offsetof(AITrafficManager, field_2c) == 0x2c);
static_assert(offsetof(AITrafficManager, field_38) == 0x38);
static_assert(offsetof(AITrafficManager, field_48) == 0x48);
static_assert(offsetof(AITrafficManager, field_4c) == 0x4c);
static_assert(offsetof(AITrafficManager, field_50) == 0x50);
static_assert(offsetof(AITrafficManager, field_54) == 0x54);
static_assert(offsetof(AITrafficManager, field_5c) == 0x5c);
static_assert(offsetof(AITrafficManager, field_60) == 0x60);
static_assert(offsetof(AITrafficManager, field_8c) == 0x8c);
static_assert(offsetof(AITrafficManager, populationBudgets) == 0x64);
static_assert(offsetof(AITrafficManager, populationRetryTimer) == 0x8c);
static_assert(offsetof(AITrafficManager, populationVehicles) == 0x94);
static_assert(offsetof(AITrafficManager, populationVehicleCount) == 0x98);
static_assert(offsetof(AITrafficManager, unk_populationSpawnNavigation) == 0xb4);
static_assert(offsetof(AITrafficManager, populationPatternTimer) == 0x39c);
static_assert(offsetof(AITrafficManager, populationPattern) == 0x3a4);
static_assert(offsetof(AITrafficManager, populationPatternHandle) == 0x3a0);
static_assert(offsetof(AITrafficManager, field_94) == 0x94);
static_assert(offsetof(AITrafficManager, field_98) == 0x98);
static_assert(offsetof(AITrafficManager, field_9c) == 0x9c);
static_assert(offsetof(AITrafficManager, field_ac) == 0xac);
static_assert(offsetof(AITrafficManager, field_35c) == 0x35c);
static_assert(offsetof(AITrafficManager, field_39c) == 0x39c);
static_assert(offsetof(AITrafficManager, field_3a4) == 0x3a4);

}  // namespace nfs::ai

static_assert(sizeof(nfs::ai::AITrafficManager) == 0x3b4);
static_assert(offsetof(nfs::ai::AITrafficManager, activity) == 0);
static_assert(offsetof(nfs::ai::AITrafficManager, populationListener) == 0x48);
static_assert(offsetof(nfs::ai::AITrafficManager, vehicleCache) == 0x50);
static_assert(offsetof(nfs::ai::AITrafficManager, ownedPopulationVehicles) == 0x90);
static_assert(offsetof(nfs::ai::AITrafficManager, patternCatalog) == 0xa4);
static_assert(offsetof(nfs::ai::AITrafficManager, ownedPattern) == 0x3a0);
