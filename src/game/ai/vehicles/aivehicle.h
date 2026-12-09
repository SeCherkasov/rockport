#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::ai {

// 0x0043A9A0: thiscall params + three raw task words.
// EAX returns self; RET 16. Floating words are transported without x87.
void* NFS_THISCALL Construct_43a9a0(void* self, void* params,
                                   unsigned intervalWord, unsigned phaseWord,
                                   unsigned mode);

// AIVehicle, as its methods read it. The base is the head of the object;
// IVehicleAI lies at +0x4C and AIAvoidable at +0x54 (the constructor
// 0x0043A9A0 stores their vtables there), a second vtable at +0x8. Offsets
// are from the bodies at 0x004081E0..0x00442AF0 in this subsystem and
// 0x00414CE0, 0x00422480; the size is the operand of FastMem_Alloc in
// AIVehicle::Construct (0x0043CF40, `push 0x73c`). Offsets written with two
// types stay At<> in the bodies and are not fields here.
struct AIVehicle {
    // Native ECX is the borrowed pursuit-state port at vehicle+0x70C.
    static void NFS_THISCALL AddCostToPursuitState(void* borrowedState, int cost);
    static bool NFS_THISCALL IsWayClear(AIVehicle* self, unsigned char backwards);
    static AIVehicle* NFS_THISCALL Delete(AIVehicle* self, unsigned flags)
        __attribute__((naked, noipa));
    template <unsigned Offset>
    static AIVehicle* NFS_THISCALL DeleteFromQueryInterface(void*, unsigned)
        __attribute__((naked, noipa));
    void* Destroy();
    static void* NFS_THISCALL DestroyEntry(AIVehicle*);
    // The 0x43CDE0/0x43CEB0 variant installs four query-interface tables on this view.
    static AIVehicle* NFS_THISCALL ConstructWithQueryInterfaces(AIVehicle*, void* owner);
    AIVehicle* InitializeQueryInterfaces(void* owner);
    static void* CreateWithQueryInterfaces(unsigned owner);
    void NFS_THISCALL UpdateReverseOverride(unsigned elapsedWord);
    void NFS_THISCALL UpdatePedals(unsigned unusedWord);
    void UpdateReverseSelection();
    void NFS_THISCALL UpdateSteering(unsigned unusedWord);
    long double GetLookAhead();
    long double GetPathDistanceRemaining();
    unsigned char GetAvoidanceInfo(unsigned unusedWord, unsigned* left, unsigned* right);
    void ResetDriveToNavigation(unsigned mode);
    unsigned char PlaceFromNavigation(void* other);
    unsigned char PlaceOnSegment(unsigned segment, unsigned laneWord, unsigned offsetWord);
    unsigned char PlaceAtRoadPosition(const void* point, const void* heading);
    // 0x415080: base-object receiver, no stack arguments; preserves full EAX.
    unsigned UpdateRoadNavigation();
    static unsigned NFS_THISCALL UpdateRoadNavigationEntry(AIVehicle*)
        __attribute__((noipa, force_align_arg_pointer));
    void* UpdateLookAhead();
    void* CollisionNavigation(void* subject, unsigned sampleAmount);
    unsigned char* GetBodyReference();
    // Borrowed owner used by Avoidable and the route-body queries.
    void* GetVehicleOwner() const;
    void* GetVehicleInterface() const;
    // IVehicleAI starts at +0x4c; these native slots receive that interface.
    static void* NFS_THISCALL GetOwnerFromVehicleAI(void* vehicleAI);
    static void* NFS_THISCALL GetVehicleFromVehicleAI(void* vehicleAI);
    unsigned char IsOnLegalRoad();
    void AttachOwnerListeners(void* const* owner);
    void DetachOwnerListeners(const void* record);
    void ActivateComponents();
    void DeactivateComponents();
    void* Initialize(volatile unsigned* arguments);
    static int NFS_THISCALL DefaultPriority(const AIVehicle*);
    void SimulateTask(unsigned step);
    bool AcceptTask(unsigned event, unsigned parameter);
    unsigned char PublishAvoidable(unsigned* position, float* radius);
    bool CanRespawn(unsigned char asked);
    void EnableSimplePhysics();
    void DisableSimplePhysics();
    static void NFS_THISCALL Update(AIVehicle*, unsigned elapsedWord);
    static void NFS_THISCALL UpdateSimplePhysics(AIVehicle*, float elapsed);
    void OnDriving(unsigned request);
    void ResetRuntimeState();
    static void NFS_THISCALL ResetRuntimeStateNative(AIVehicle* self)
        __attribute__((force_align_arg_pointer));
    unsigned ResetDriving();
    unsigned ClearReverseOverride();
    void RequestReverse();
    void RequestSteering();
    void RequestPedals();
    void UpdateNitrous();
    int IsCurrentGoal(const unsigned* goal) const;
    static bool NFS_STDCALL ProbeWorldSegment(const float* from, const float* to);

private:
    struct Destruction;
    static void RunDestruction(void*);
    static void ReleaseDestructionPart(void*);
    static void UnwindDestruction(void*);
    static AIVehicle* DeleteIncoming(AIVehicle*, const volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    void* FindRuntimeFeature(unsigned key);
    struct PursuitCost;
    struct WayProbe;
    void CaptureWayProbe(WayProbe& probe);
    void ProjectWayProbe(WayProbe& probe);
    struct QueryCreation;
    void InstallQueryInterfaceTables();
    static void* RunQueryCreation(const volatile unsigned* owner);
    static void BuildQueryCreation(void* payload);
    static void ReleaseQueryAllocation(void* payload);
    friend struct DrivingRequestEntry;
    unsigned long long PrepareReverseOverride(volatile unsigned& value);
    unsigned* ReadActionName(const volatile unsigned& output);
    struct FrameUpdate;
    struct SimplePhysics;
    struct PhysicsHandover;
    bool SelectDetailedPhysics(PhysicsHandover& transfer);
    void CapturePhysicsState(PhysicsHandover& transfer);
    void PublishDetailedPhysics(PhysicsHandover& transfer);
    void NotifyDetailedPhysics();
    friend struct VehicleRuntimeEntry;
    friend struct RespawnPolicyEntry;
    friend struct WorldProbeEntry;
    struct WorldProbe;
    void SimulateTaskArgument(const volatile unsigned& step);
    unsigned DispatchTaskArgument(volatile unsigned* arguments);
    bool RefreshTaskPeer();
    unsigned RequestTaskAmount(volatile unsigned& event);
    unsigned FinishTaskRequest();
    unsigned PublishAvoidableArgument(const volatile unsigned* arguments, unsigned residue);
    static void StoreAvoidableRadius(void* body, const volatile float& radius,
                                     const volatile unsigned* arguments);
    unsigned RespawnDecision(unsigned char asked, unsigned residue);
    static unsigned ProbeWorldSegmentResult(const float* from, const float* to, unsigned residue);
    static void GatherWorldSegment(WorldProbe& probe, const float* from, const float* to);
    static unsigned TraceWorldSegment(WorldProbe& probe);
    friend struct VehicleConstructionEntry;
    struct Construction;
    static void BuildVehicle(void* payload);
    static void ReleaseConstructionPart(void* payload);
    static void UnwindConstruction(void* payload);
    void RegisterVehicleInterfaces(Construction& operation);
    void InitializeVehicleTuning(Construction& operation);
    void InitializeVehicleResources(Construction& operation);
    void ConfigureVehicleNavigation(Construction& operation);
    void RegisterVehicleTask(volatile unsigned* arguments);
    friend struct CollisionNavigationEntry;
    struct CollisionSampling;
    void* CollisionNavigationArguments(const volatile unsigned* arguments);
    bool BeginCollisionNavigation(const volatile unsigned& amount, CollisionSampling& sampling);
    void GatherCollisionFrame(CollisionSampling& sampling);
    void SampleCollisionGeometry(CollisionSampling& sampling);
    static void CombineCollisionSample(CollisionSampling& sampling, void* first, void* second);
    void InitializeCollisionNavigation(void* payload, unsigned subject);
    friend struct DriverControlsEntry;
    friend struct RoadPlacementEntry;
    friend struct RoutePerceptionEntry;
    struct PathDistance;
    struct AvoidanceProbe;
    struct LookAheadProbe;
    void* RouteBody();
    void GatherPathDistance(PathDistance& operation);
    long double ProjectPathDistance(PathDistance& operation);
    unsigned char GetAvoidanceInfoArgument(const volatile unsigned* arguments);
    void GatherAvoidanceProbe(AvoidanceProbe& operation);
    void BuildAvoidanceSegment(AvoidanceProbe& operation);
    bool TraceAvoidanceSegment(AvoidanceProbe& operation);
    void PublishAvoidanceNormal(AvoidanceProbe& operation);
    void ResetDriveToNavigationArgument(const volatile unsigned& mode);
    unsigned char PlaceFromNavigationArgument(const volatile unsigned& other);
    unsigned char PlaceOnSegmentArgument(const volatile unsigned* arguments);
    unsigned char PublishRoadPlacement(void* nav);
    bool LookAheadDue();
    void ConfigureLookAhead(LookAheadProbe& operation);
    void AdvanceLookAhead(LookAheadProbe& operation);
    static void RunLookAhead(void* payload);
    static void DestroyLookAhead(void* payload);
    unsigned long long SelectReverseExpiry(const volatile unsigned& elapsed);
    unsigned long long SelectPedalOutput();

public:
    unsigned field_0;
    unsigned char pad_4[0x4];
    unsigned field_8;
    unsigned char pad_c[0x21];
    unsigned char field_2d;
    unsigned char pad_2e[0x6];
    void* field_34;
    unsigned char pad_38[0xc];
    unsigned field_44;
    void* field_48;
    unsigned char pad_4c[0x4];
    void* field_50;
    unsigned field_54;
    unsigned char pad_58[4];
    unsigned char unk_5c[0x10];
    void* actionHolder;
    void* field_70;
    union { unsigned char pad_74[0xc]; float roadDirection[3]; };
    union {
        unsigned drivingRequests;
        struct { unsigned char field_80; unsigned char unk_81[3]; };
    };
    union {
        unsigned char unk_84[0x10];
        struct { void* volatile collisionGeometry; unsigned char unk_88[0xc]; };
    };
    unsigned reverseOverrideWord;
    union { unsigned field_98; void* volatile collisionNavigator; };
    unsigned char field_9c;
    unsigned char pad_9d[0x3];
    void* field_a0;
    unsigned short field_a4;
    unsigned char field_a6;
    unsigned char field_a7;
    unsigned char field_a8;
    unsigned char pad_a9[0x3];
    unsigned taskEventId;
    float respawnElapsed;
    unsigned char field_b4;
    unsigned char pad_b5[0x3];
    void* volatile pendingGoalAction;
    void* field_bc;
    void* field_c0;
    union { unsigned field_c4; unsigned currentGoalKey; };
    float avoidableRadius;
    void* simulationContext;
    union { void* field_d0; void* volatile bodyState; };
    union { void* field_d4; void* reverseController; };
    void* field_d8;
    void* field_dc;
    void* field_e0;
    void* field_e4;
    void* field_e8;
    unsigned field_ec;
    unsigned field_f0;
    unsigned field_f4;
    unsigned field_f8;
    unsigned field_fc;
    unsigned field_100;
    unsigned field_104;
    unsigned field_108;
    float field_10c;
    float field_110;
    float field_114;
    unsigned field_118;
    unsigned field_11c;
    unsigned field_120;
    float field_124;
    unsigned char pad_128[0x8];
    float field_130;
    float field_134;
    float field_138;
    unsigned short field_13c;
    short field_13e;
    unsigned char pad_140[0x50];
    unsigned char field_190;
    unsigned char field_191;
    unsigned char field_192;
    unsigned char field_193;
    unsigned char pad_194[0x3a];
    short field_1ce;
    unsigned char pad_1d0[0x8];
    float field_1d8;
    unsigned char pad_1dc[0x20];
    float field_1fc;
    unsigned char pad_200[0x204];
    float field_404;
    unsigned char pad_408[0x70];
    unsigned char field_478;
    unsigned char field_479;
    unsigned char field_47a;
    unsigned char field_47b;
    unsigned char pad_47c[0x38];
    signed char field_4b4;
    unsigned char pad_4b5[0x1];
    unsigned short field_4b6;
    unsigned char pad_4b8[0x8];
    float field_4c0;
    unsigned char pad_4c4[0x20];
    float field_4e4;
    unsigned char pad_4e8[0x228];
    unsigned field_710;
    unsigned field_714;
    unsigned field_718;
    unsigned field_71c;
    unsigned field_720;
    unsigned field_724;
    unsigned field_728;
    unsigned field_72c;
    unsigned field_730;
    unsigned field_734;
    unsigned char pad_738[0x4];
};

static_assert(offsetof(AIVehicle, field_0) == 0x0);
static_assert(offsetof(AIVehicle, field_8) == 0x8);
static_assert(offsetof(AIVehicle, field_2d) == 0x2d);
static_assert(offsetof(AIVehicle, field_34) == 0x34);
static_assert(offsetof(AIVehicle, field_44) == 0x44);
static_assert(offsetof(AIVehicle, field_48) == 0x48);
static_assert(offsetof(AIVehicle, pad_4c) == 0x4c);
static_assert(offsetof(AIVehicle, field_50) == 0x50);
static_assert(offsetof(AIVehicle, field_54) == 0x54);
static_assert(offsetof(AIVehicle, field_70) == 0x70);
static_assert(offsetof(AIVehicle, field_80) == 0x80);
static_assert(offsetof(AIVehicle, drivingRequests) == 0x80);
static_assert(offsetof(AIVehicle, reverseOverrideWord) == 0x94);
static_assert(offsetof(AIVehicle, actionHolder) == 0x6c);
static_assert(offsetof(AIVehicle, currentGoalKey) == 0xc4);
static_assert(offsetof(AIVehicle, reverseController) == 0xd4);
static_assert(offsetof(AIVehicle, collisionGeometry) == 0x84);
static_assert(offsetof(AIVehicle, collisionNavigator) == 0x98);
static_assert(offsetof(AIVehicle, field_98) == 0x98);
static_assert(offsetof(AIVehicle, field_9c) == 0x9c);
static_assert(offsetof(AIVehicle, field_a0) == 0xa0);
static_assert(offsetof(AIVehicle, field_a4) == 0xa4);
static_assert(offsetof(AIVehicle, field_a6) == 0xa6);
static_assert(offsetof(AIVehicle, field_a7) == 0xa7);
static_assert(offsetof(AIVehicle, field_a8) == 0xa8);
static_assert(offsetof(AIVehicle, field_b4) == 0xb4);
static_assert(offsetof(AIVehicle, field_bc) == 0xbc);
static_assert(offsetof(AIVehicle, field_c0) == 0xc0);
static_assert(offsetof(AIVehicle, pendingGoalAction) == 0xb8);
static_assert(offsetof(AIVehicle, field_c4) == 0xc4);
static_assert(offsetof(AIVehicle, bodyState) == 0xd0);
static_assert(offsetof(AIVehicle, field_d0) == 0xd0);
static_assert(offsetof(AIVehicle, field_d4) == 0xd4);
static_assert(offsetof(AIVehicle, field_d8) == 0xd8);
static_assert(offsetof(AIVehicle, field_dc) == 0xdc);
static_assert(offsetof(AIVehicle, field_e0) == 0xe0);
static_assert(offsetof(AIVehicle, field_e4) == 0xe4);
static_assert(offsetof(AIVehicle, field_e8) == 0xe8);
static_assert(offsetof(AIVehicle, field_ec) == 0xec);
static_assert(offsetof(AIVehicle, field_f0) == 0xf0);
static_assert(offsetof(AIVehicle, field_f4) == 0xf4);
static_assert(offsetof(AIVehicle, field_f8) == 0xf8);
static_assert(offsetof(AIVehicle, field_fc) == 0xfc);
static_assert(offsetof(AIVehicle, field_100) == 0x100);
static_assert(offsetof(AIVehicle, field_104) == 0x104);
static_assert(offsetof(AIVehicle, field_108) == 0x108);
static_assert(offsetof(AIVehicle, field_10c) == 0x10c);
static_assert(offsetof(AIVehicle, field_110) == 0x110);
static_assert(offsetof(AIVehicle, field_114) == 0x114);
static_assert(offsetof(AIVehicle, field_118) == 0x118);
static_assert(offsetof(AIVehicle, field_11c) == 0x11c);
static_assert(offsetof(AIVehicle, field_120) == 0x120);
static_assert(offsetof(AIVehicle, field_124) == 0x124);
static_assert(offsetof(AIVehicle, field_130) == 0x130);
static_assert(offsetof(AIVehicle, field_134) == 0x134);
static_assert(offsetof(AIVehicle, field_138) == 0x138);
static_assert(offsetof(AIVehicle, field_13c) == 0x13c);
static_assert(offsetof(AIVehicle, field_13e) == 0x13e);
static_assert(offsetof(AIVehicle, field_190) == 0x190);
static_assert(offsetof(AIVehicle, field_191) == 0x191);
static_assert(offsetof(AIVehicle, field_192) == 0x192);
static_assert(offsetof(AIVehicle, field_193) == 0x193);
static_assert(offsetof(AIVehicle, field_1ce) == 0x1ce);
static_assert(offsetof(AIVehicle, field_1d8) == 0x1d8);
static_assert(offsetof(AIVehicle, field_1fc) == 0x1fc);
static_assert(offsetof(AIVehicle, field_404) == 0x404);
static_assert(offsetof(AIVehicle, field_478) == 0x478);
static_assert(offsetof(AIVehicle, field_479) == 0x479);
static_assert(offsetof(AIVehicle, field_47a) == 0x47a);
static_assert(offsetof(AIVehicle, field_47b) == 0x47b);
static_assert(offsetof(AIVehicle, field_4b4) == 0x4b4);
static_assert(offsetof(AIVehicle, field_4b6) == 0x4b6);
static_assert(offsetof(AIVehicle, field_4c0) == 0x4c0);
static_assert(offsetof(AIVehicle, field_4e4) == 0x4e4);
static_assert(offsetof(AIVehicle, field_710) == 0x710);
static_assert(offsetof(AIVehicle, field_714) == 0x714);
static_assert(offsetof(AIVehicle, field_718) == 0x718);
static_assert(offsetof(AIVehicle, field_71c) == 0x71c);
static_assert(offsetof(AIVehicle, field_720) == 0x720);
static_assert(offsetof(AIVehicle, field_724) == 0x724);
static_assert(offsetof(AIVehicle, field_728) == 0x728);
static_assert(offsetof(AIVehicle, field_72c) == 0x72c);
static_assert(offsetof(AIVehicle, field_730) == 0x730);
static_assert(offsetof(AIVehicle, field_734) == 0x734);
static_assert(offsetof(AIVehicle, taskEventId) == 0xac);
static_assert(offsetof(AIVehicle, respawnElapsed) == 0xb0);
static_assert(offsetof(AIVehicle, avoidableRadius) == 0xc8);
static_assert(offsetof(AIVehicle, simulationContext) == 0xcc);
static_assert(sizeof(AIVehicle) == 0x73c);

}  // namespace nfs::ai

