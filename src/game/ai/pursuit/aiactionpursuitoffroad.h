#pragma once

#include <cstddef>

#include "core/original.h"

namespace nfs::ai {
struct OffroadNativeServices;

// 0x00412310: ECX is the action, one writable three-float output vector,
// ret 4. Early exits leave the vector unchanged; the physical EAX reply is live.
void NFS_THISCALL AIActionPursuitOffRoad_UpdateAvoidWalls(void* self, float* away);

// 0x00427040: vtable_00891304[9], action in ECX, one float timestep,
// ret 4. No return value or x87 result.
void NFS_THISCALL Update_427040(void* self, float dT);

// 0x00420400 and 0x00406B70: action in ECX, one writable three-float
// output vector, ret 4. Neither method returns an integer or x87 result.
void NFS_THISCALL UpdateSeek_420400(void* self, float* seek);
void NFS_THISCALL AIActionPursuitOffRoad_UpdateRoadAffinity(void* self, float* away);

// AIActionPursuitOffRoad, as its methods read it. Offsets and types are
// from the bodies at 0x00406B70, 0x00412200, 0x00412310, 0x00420240,
// 0x00420400, 0x00427040. The allocation at 0x00420390 proves size 0xC0.
struct __attribute__((may_alias)) AIActionPursuitOffRoad {
    unsigned field_0;
    unsigned char pad_4[0x4];
    unsigned field_8;
    unsigned char pad_c[0x24];
    void* volatile owner;
    unsigned char unk34[0x14];
    union { void* field_48; void* volatile vehicleAI; };
    union { void* field_4c; void* volatile rigidBody; };
    union { void* field_50; void* volatile vehicle; };
    union { void* field_54; void* volatile pursuitAI; };
    void* field_58;
    union { void* field_5c; void* volatile input; };
    unsigned char field_60;
    unsigned char pad_61[0x43];
    float field_a4;
    unsigned field_a8;
    unsigned field_ac;
    union { unsigned char pad_b0[0x4]; float speedLimit; };
    unsigned char field_b4;
    unsigned char pad_b5[0x3];
    union { unsigned countdownWord; volatile float nosCountdown; };
    union { unsigned char field_bc; unsigned char volatile targetNos; };
#if defined(__x86_64__)
    // Required native adapter for the original sorted interface registry.
    void* (*findInterface)(void* registry, unsigned typeKey);
    const OffroadNativeServices* nativeServices;
#endif

    static AIActionPursuitOffRoad* Construct(void*,void* const*,unsigned);
    static void* Create(const volatile unsigned& actualOwner);
    void* Destroy();
    void* Delete(const volatile unsigned& actualFlags);
    unsigned Rebind(const volatile unsigned* kind);
    unsigned CanBeAttempted();
    unsigned IsIdle();
    unsigned ChaseReach();
    bool CanReach() { return static_cast<unsigned char>(ChaseReach()) != 0; }
    unsigned Start();
    unsigned AvoidWallsArgument(float* const volatile& actualOutput);

    void Update(float elapsed);
    void UpdateArgument(const volatile unsigned& elapsed);
    void UpdateSeek(float* seek);
    void UpdateSeekArgument(float* const volatile& seek);
    void UpdateRoadAffinity(float* away);
    void UpdateRoadAffinityArgument(float* const volatile& away);

private:
    struct Construction;
    struct ReachProbe;
    void SnapshotChaseTarget(ReachProbe&);
    bool CheckPositionReach(ReachProbe&);
    bool CheckMotionReach(ReachProbe&);
    struct WallProbe;
    static void ConstructBody(void*);
    static void UnwindConstruction(void*);
    void BindInterfaces(Construction&);
    void AssignAlternatingSide();
    void ConfigureInitialSpeed();
    void BeginRoadNavigation();
    void InitializePursuitHistory();
    unsigned PublishSpeedLimit();
    unsigned SampleWallMotion(WallProbe&,bool& slow);
    void BuildWallSegment(WallProbe&);
    unsigned ProbeWall(WallProbe&);
    unsigned ProjectWallResponse(WallProbe&,float* const volatile&);
    struct SteeringUpdate;
    struct SeekUpdate;
    struct RoadAffinityUpdate;
    void SampleTarget(SteeringUpdate&);
    void LimitSeek(SteeringUpdate&);
    void BlendSteering(SteeringUpdate&);
    void ApplyDriveCommands(SteeringUpdate&);
    void UpdateNos(SteeringUpdate&);
    void SnapshotSeekTarget(SeekUpdate&);
    void OffsetTargetRoad(SeekUpdate&);
    void ScaleSeekReach(SeekUpdate&);
    void BlendTether(SeekUpdate&);
    void PlaceOnRoad(SeekUpdate&);
    void FinishSeek(SeekUpdate&, float* const volatile&);
    void SnapshotRoadEdges(RoadAffinityUpdate&);
    void WeightRoadEdges(RoadAffinityUpdate&);
    void WriteRoadAffinity(RoadAffinityUpdate&, float* const volatile&);
};

#if !defined(__x86_64__)
static_assert(sizeof(AIActionPursuitOffRoad)==0xc0);
static_assert(offsetof(AIActionPursuitOffRoad, owner)==0x30);
static_assert(offsetof(AIActionPursuitOffRoad, field_0) == 0x0);
static_assert(offsetof(AIActionPursuitOffRoad, field_8) == 0x8);
static_assert(offsetof(AIActionPursuitOffRoad, field_48) == 0x48);
static_assert(offsetof(AIActionPursuitOffRoad, field_4c) == 0x4c);
static_assert(offsetof(AIActionPursuitOffRoad, field_50) == 0x50);
static_assert(offsetof(AIActionPursuitOffRoad, field_54) == 0x54);
static_assert(offsetof(AIActionPursuitOffRoad, field_58) == 0x58);
static_assert(offsetof(AIActionPursuitOffRoad, field_5c) == 0x5c);
static_assert(offsetof(AIActionPursuitOffRoad, field_60) == 0x60);
static_assert(offsetof(AIActionPursuitOffRoad, field_a4) == 0xa4);
static_assert(offsetof(AIActionPursuitOffRoad, field_a8) == 0xa8);
static_assert(offsetof(AIActionPursuitOffRoad, field_ac) == 0xac);
static_assert(offsetof(AIActionPursuitOffRoad, field_b4) == 0xb4);
static_assert(offsetof(AIActionPursuitOffRoad, nosCountdown) == 0xb8);
static_assert(offsetof(AIActionPursuitOffRoad, field_bc) == 0xbc);
#endif

}  // namespace nfs::ai
