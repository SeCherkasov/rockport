#pragma once

#include "core/original.h"

#include <cstddef>
#include "game/attrib/instances/attrib_instance.h"
#include "game/containers/linked_list.h"

namespace nfs::car {

// Native creator receives this three-word record by value.
struct VehicleCreationSource {
    unsigned typeName;
    unsigned kind;
    const void* parameters;
};
static_assert(sizeof(VehicleCreationSource) == 12);

// PVehicle, as its methods read it, from the object base.
// Every offset is proven by a body that reads or writes it; a word read
// under two types stays At<> in the bodies and is not a field here.
// The constructor 0x00689020 stores the vtables at +0x0, +0x8, +0x2C,
// +0x38, +0x40, +0xAC, +0xB4, +0xBC and +0xC4; a method that is a slot of
// one of the later tables gets `this` that far above the base. The size
// is not known here (the allocation was not read).
struct PVehicle {
    // Complete admission/customization transaction; returns the +2C interface.
    static void* Create(const VehicleCreationSource& source);
    static void* CreateEntry(unsigned, unsigned, const void*)
        __attribute__((naked, noipa));

    // Native construction preserves the complete storage pointer reply.
    static void* NFS_THISCALL Initialize(void* self, int kind, void* handle,
                                        void* source, void* where, unsigned fifth,
                                        const unsigned* image,
                                        const unsigned* position,
                                        const unsigned* override, unsigned ninth)
        __attribute__((force_align_arg_pointer));

    // Full-owner behavior notification; Kill receives the +0x2C interface.
    static void NFS_THISCALL OnBehaviorChanged(void* self, const void* message)
        __attribute__((force_align_arg_pointer));
    static void NFS_THISCALL Kill(void* self)
        __attribute__((force_align_arg_pointer));

    // Complete per-step simulation; physical EAX is not a C++ reply.
    static void NFS_THISCALL Simulate(void* self, float dt)
        __attribute__((force_align_arg_pointer));

    // Updates byte188 from the current task/owner or a world-height query.
    static void NFS_THISCALL UpdateGroundDecision(void* self)
        __attribute__((force_align_arg_pointer));

    // Stop/shock entries receive the +0xAC interface; task dispatch receives +0x08.
    // Stop notifications have no defined physical EAX reply.
    static void NFS_THISCALL SetStopBits(void* self, unsigned char bits)
        __attribute__((force_align_arg_pointer));
    static void NFS_THISCALL ClearStopBits(void* self, unsigned char bits)
        __attribute__((force_align_arg_pointer));
    static bool NFS_THISCALL DispatchTask(void* self, void* task, void* data)
        __attribute__((force_align_arg_pointer));
    static unsigned NFS_THISCALL IsInShock(void* self)
        __attribute__((force_align_arg_pointer));

    // Native effects step consumes one binary32 word; no C++ reply.
    static void NFS_THISCALL UpdateEffects(void* self, float step)
        __attribute__((force_align_arg_pointer));

    // Updates signed speed, its magnitude and the body vector from the object base.
    static void NFS_THISCALL UpdateSpeed(void* self)
        __attribute__((force_align_arg_pointer));

    // Complete heading blend; the native entry receives the +AC movement face.
    float* ComputeHeading(float* heading);
    static float* NFS_THISCALL BodyVelocityEntry(void* movementFace)
        __attribute__((naked, noipa));
    static float* NFS_THISCALL ComputeHeadingEntry(void* movementFace, float* heading)
        __attribute__((naked, noipa));

    // Seven raw tuning words; native entries receive the +AC movement face.
    unsigned* GetTunings() __attribute__((noipa, force_align_arg_pointer));
    void SetTunings(const unsigned* values)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned* NFS_THISCALL GetTuningsEntry(void* movementFace)
        __attribute__((noipa, force_align_arg_pointer));
    static void NFS_THISCALL SetTuningsEntry(void* movementFace, const unsigned* values)
        __attribute__((naked, noipa));

    // Queries receive the +0xAC movement interface and keep complete replies.
    static void* NFS_THISCALL GetBodyInterface(void* self)
        __attribute__((force_align_arg_pointer));
    static void* NFS_THISCALL GetBodyInterfaceAlias(void* self)
        __attribute__((force_align_arg_pointer));
    static unsigned NFS_THISCALL GetInterfaceFlagBit1(void* self)
        __attribute__((force_align_arg_pointer));
    static unsigned NFS_THISCALL IsDestroyed(void* self)
        __attribute__((force_align_arg_pointer));
    static unsigned NFS_THISCALL HasAnyFlags(void* self, unsigned mask)
        __attribute__((force_align_arg_pointer));

    // Pose-record slot receives the +0xB4 interface; only AL is defined.
    static bool NFS_THISCALL CapturePoseRecord(void* self, void* unused, void* record)
        __attribute__((force_align_arg_pointer));

    // Mode transitions and activation receive the +0xAC movement interface.
    static void NFS_THISCALL SetMode(void* self, int mode)
        __attribute__((force_align_arg_pointer));
    static void NFS_THISCALL Activate(void* self)
        __attribute__((force_align_arg_pointer));
    static void NFS_THISCALL Deactivate(void* self)
        __attribute__((force_align_arg_pointer));

    // Native entries receive the +0xAC interface; SetModeWord keeps the full reply.
    static unsigned NFS_THISCALL SetModeWord(void* self, unsigned mode)
        __attribute__((force_align_arg_pointer));
    static void NFS_THISCALL SetBehaviorValue(void* self, int value)
        __attribute__((force_align_arg_pointer));
    static void NFS_THISCALL ReloadPendingBehaviors(void* self)
        __attribute__((force_align_arg_pointer));

    // Capture the current raw body pose and reload its behavior bindings.
    static void NFS_THISCALL ReloadBehaviors(void* self)
        __attribute__((force_align_arg_pointer));

    // The key flag belongs to the owner; animation receives its +0xAC interface.
    static void NFS_THISCALL SetBehaviorKeyFlag(void* self, const unsigned* key,
                                               unsigned char flag)
        __attribute__((force_align_arg_pointer));
    static void NFS_THISCALL SetAnimating(void* self, unsigned char state)
        __attribute__((force_align_arg_pointer));

    // Receives the +0xAC movement interface; synchronizes speed dependents.
    static void NFS_THISCALL SetSpeed(void* self, float speed)
        __attribute__((force_align_arg_pointer));

    // Native lifecycle entries have no defined C++ reply.
    static void NFS_THISCALL RegisterModes(void* self)
        __attribute__((force_align_arg_pointer));
    static void NFS_THISCALL Reset(void* self)
        __attribute__((force_align_arg_pointer));
    static void NFS_THISCALL EnterMode(void* self, int mode)
        __attribute__((force_align_arg_pointer));
    static void NFS_THISCALL LeaveMode(void* self, int mode)
        __attribute__((force_align_arg_pointer));

    // Complete teardown; the native entry has no defined C++ reply.
    static void NFS_THISCALL Destroy(void* self)
        __attribute__((force_align_arg_pointer));

    // Native scalar deletion takes the flags word by value.
    static void* NFS_THISCALL Delete(void* self, unsigned flags)
        __attribute__((force_align_arg_pointer));

    // Takes the established placement interface; no new base adjustment is inferred.
    static unsigned char PlaceOnGround(void* port, const unsigned* position,
                                       const void* forward);

    unsigned char pad_0[0x30];
    void* field_30;
    void* field_34;
    unsigned char pad_38[0x10];
    unsigned char field_48;
    unsigned char pad_49[0x2f];
    void* field_78;
    void* field_7c;
    unsigned char pad_80[0x14];
    void* field_94;
    unsigned char pad_98[0x30];
    containers::RingLinks physicsRegistryLink;
    ::nfs::attrib::Attrib_Instance attributes;
    void* field_d8;
    unsigned char pad_dc[0x8];
    void* tuningRecord;
    void* field_e8;
    void* field_ec;
    void* field_f0;
    void* field_f4;
    void* field_f8;
    void* field_fc;
    unsigned field_100;
    void* field_104;
    void* field_108;
    void* field_10c;
    unsigned field_110;
    void* effectsTask;
    unsigned char pad_118[0x4];
    float signedSpeed;
    float absoluteSpeed;
    float speedometer;
    unsigned field_128;
    float slipAngle;
    unsigned field_130;
    float bodyVelocity[3];
    unsigned driverClass;
    unsigned field_144;
    unsigned char pad_148[0x8];
    unsigned field_150;
    unsigned char forceStopBits;
    unsigned char pad_155[0x3];
    unsigned mode;
    unsigned char animationState;
    unsigned char pad_15d[0x3];
    unsigned field_160;
    unsigned field_164;
    unsigned char pad_168[0x14];
    unsigned char field_17c;
    unsigned char pad_17d[0x3];
    float offscreenTime;
    float onscreenTime;
    unsigned char field_188;
    unsigned char pad_189[0x3];
    unsigned field_18c;
    unsigned char pad_190[0x14];
    unsigned char field_1a4;
    unsigned char pad_1a5[0x3];
    unsigned field_1a8;

private:
    struct CreationFrame;
    struct Creation;
    static void* CreateIncoming(CreationFrame*, volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static void RunCreation(void*);
    static void UnwindCreation(void*);
    static void CaptureCreationSource(Creation&);
    static bool PrepareCreationCustomization(Creation&);
    static bool PrepareCreationDemand(Creation&);
    static void ConstructAdmittedVehicle(Creation&);
    static void FinishCreation(Creation&);
    static void ReleaseCreationPrimary(void*);
    static void RollbackCreationOnceFlag(void*);
    static void ReleaseCreationList(void*);
    static void ReleaseCreationReference(void*);
    static void ReleaseCreationSecondary(void*);
    static void ReleaseCreationAllocation(void*);

    static void SetTuningsIncoming(PVehicle*, const volatile unsigned&)
        __attribute__((noipa, force_align_arg_pointer));

    struct HeadingFrame;
    static float* ComputeHeadingIncoming(PVehicle*, void*, volatile unsigned*,
                                         volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));

    static void RefreshSuspensionBehavior(void* self, void* store);
    static void RefreshPowertrainBehavior(void* self, void* store);

    static void CaptureBehaviorPose(void* face, unsigned (&position)[3],
                                     unsigned (&matrix)[16]);

    static void ClearAnimationTree(void* self);

    static void AccumulateControlTime(void* self, float dt,
                                      const unsigned& key, void*& entry);
    static void RefreshSimulationInterfaces(void* self, void* face);
    static void UpdateDrivingState(void* self, float dt);
    static void AdvanceDrivingCountdown(void* self, void* face, float dt);

    static void RemoveRegisteredModes(unsigned char* modes);
    static void PopulateRegisteredModes(PVehicle* pvehicle, unsigned char* modes);
    static void PublishModeMembership(void* self, unsigned char* modes);

    static void ConstructInterfaces(void* self, void* handle);
    static void InitializeConstructionState(void* self, int kind, unsigned fifth,
                                            const unsigned* position,
                                            const unsigned* override, unsigned ninth);
    static void PublishConstructionBindings(void* self, const unsigned* image);
    static void ActivateConstruction(void* self, unsigned& name);
    static void PlaceConstruction(void* self, void* source, void* where,
                                  unsigned (&generated)[16], unsigned (&copy)[16]);
    static void FinishConstruction(void* self);
    static void JoinConstructionInterface(void* self, unsigned offset, unsigned key,
                                          unsigned vtable);
    static void* ConstructionAttribute(void* self, unsigned key);

    static void RestoreDestructionTables(void* self, unsigned char* sub, unsigned char* second, unsigned char* third);
    static void ReleaseRuntimeBindings(PVehicle* pvehicle, void* self, unsigned char* sub);
    static void ReleaseOwnedContainers(void* self, unsigned char* base);
    static void RetireBaseInterfaces(void* self, unsigned char* base, unsigned char* sub, unsigned char* second, unsigned char* third);

    struct GroundPlacement;
    static void NotifyGroundPlacement(GroundPlacement&);
    static void PrepareGroundPlacement(GroundPlacement&);
    static void ProbeGroundPlacement(GroundPlacement&);
    static void FitGroundPlacement(GroundPlacement&, void* corners);
    static void CommitGroundPlacement(GroundPlacement&);
    static unsigned char FinishGroundPlacement(GroundPlacement&);
};

static_assert(offsetof(PVehicle, field_30) == 0x30);
static_assert(offsetof(PVehicle, field_34) == 0x34);
static_assert(offsetof(PVehicle, field_48) == 0x48);
static_assert(offsetof(PVehicle, field_78) == 0x78);
static_assert(offsetof(PVehicle, field_7c) == 0x7c);
static_assert(offsetof(PVehicle, field_94) == 0x94);
static_assert(offsetof(PVehicle, physicsRegistryLink) == 0xc8);
// 0x00689154 constructs the attribute instance at +0xD0; getter
// 0x00688070 returns this prefix from the +0xAC interface.
static_assert(offsetof(PVehicle, attributes) == 0xd0);
static_assert(offsetof(PVehicle, field_d8) == 0xd8);
static_assert(offsetof(PVehicle, tuningRecord) == 0xe4);
static_assert(offsetof(PVehicle, field_e8) == 0xe8);
static_assert(offsetof(PVehicle, field_ec) == 0xec);
static_assert(offsetof(PVehicle, field_f0) == 0xf0);
static_assert(offsetof(PVehicle, field_f4) == 0xf4);
static_assert(offsetof(PVehicle, field_f8) == 0xf8);
static_assert(offsetof(PVehicle, field_fc) == 0xfc);
static_assert(offsetof(PVehicle, field_100) == 0x100);
static_assert(offsetof(PVehicle, field_104) == 0x104);
static_assert(offsetof(PVehicle, field_108) == 0x108);
static_assert(offsetof(PVehicle, field_10c) == 0x10c);
static_assert(offsetof(PVehicle, field_110) == 0x110);
static_assert(offsetof(PVehicle, effectsTask) == 0x114);
static_assert(offsetof(PVehicle, signedSpeed) == 0x11c);
static_assert(offsetof(PVehicle, absoluteSpeed) == 0x120);
static_assert(offsetof(PVehicle, speedometer) == 0x124);
static_assert(offsetof(PVehicle, field_128) == 0x128);
static_assert(offsetof(PVehicle, slipAngle) == 0x12c);
static_assert(offsetof(PVehicle, field_130) == 0x130);
static_assert(offsetof(PVehicle, bodyVelocity) == 0x134);
static_assert(offsetof(PVehicle, driverClass) == 0x140);
static_assert(offsetof(PVehicle, field_144) == 0x144);
static_assert(offsetof(PVehicle, field_150) == 0x150);
static_assert(offsetof(PVehicle, forceStopBits) == 0x154);
static_assert(offsetof(PVehicle, mode) == 0x158);
static_assert(offsetof(PVehicle, animationState) == 0x15c);
static_assert(offsetof(PVehicle, field_160) == 0x160);
static_assert(offsetof(PVehicle, field_164) == 0x164);
static_assert(offsetof(PVehicle, field_17c) == 0x17c);
static_assert(offsetof(PVehicle, offscreenTime) == 0x180);
static_assert(offsetof(PVehicle, onscreenTime) == 0x184);
static_assert(offsetof(PVehicle, field_188) == 0x188);
static_assert(offsetof(PVehicle, field_18c) == 0x18c);
static_assert(offsetof(PVehicle, field_1a4) == 0x1a4);
static_assert(offsetof(PVehicle, field_1a8) == 0x1a8);

}  // namespace nfs::car
