#pragma once

#include <cstddef>
#include <cstdint>
#include "core/original.h"
#include "game/car/physics/vehicle_grid.h"
#include "game/car/physics/rigidbody_motion.h"
#include "game/car/physics/rigidbody_dynamics.h"
#include "game/car/physics/rigidbody_lifecycle.h"

namespace nfs::car {
using RigidBodyTableWord = std::uintptr_t;
struct CollisionFrame;

struct __attribute__((may_alias)) BodyCollisionPolicy {
    union {
        unsigned char unknown_00[0xfc];
        struct {
            unsigned char unknown_00_2f[0x30];
            unsigned inertiaWords[3];
            float collisionScale;
            unsigned char unknown_40_fb[0xbc];
        };
    };
    unsigned char disableGround;
    unsigned char immobile;
    unsigned char disableWorld;
    unsigned char instance3D;
};
static_assert(offsetof(BodyCollisionPolicy, disableGround) == 0xfc);
static_assert(offsetof(BodyCollisionPolicy, inertiaWords) == 0x30);
static_assert(offsetof(BodyCollisionPolicy, collisionScale) == 0x3c);
static_assert(offsetof(BodyCollisionPolicy, immobile) == 0xfd);
static_assert(offsetof(BodyCollisionPolicy, disableWorld) == 0xfe);
static_assert(offsetof(BodyCollisionPolicy, instance3D) == 0xff);

// RigidBody (zPhysics.obj), the full object as its methods read it.
// Offsets are from the bodies of its methods; those reached through the
// interface tables the constructor 0x006B59F0 lays at +0x48 (0x008AC390),
// +0x50 (0x008AC4A0), +0x60 (0x008AC354) and +0x64 (0x008AC350) take `this`
// that far in and are counted back to the start here. The size is not known.
struct __attribute__((may_alias)) RigidBody {
    union { RigidBodyTableWord field_0; RigidBodyTableWord table; };
    unsigned char pad_4[0x4];
    union { RigidBodyTableWord field_8; RigidBodyTableWord secondaryTable; };
    unsigned char pad_c[0x28];
    union { void* field_34; void* simable; };
    unsigned char pad_38[0x10];
    RigidBodyTableWord motionTable;
    void* motionOwner;
    RigidBodyTableWord collisionTable;
    void* collisionOwner;
    RigidBodyTableWord articulationTable;
    void* articulationOwner;
    RigidBodyTableWord articulationSecondaryTable;
    union { RigidBodyTableWord field_64; RigidBodyTableWord articulationTertiaryTable; };
    RigidBodyTableWord listedTable;
    void* listedOwner;
    void* next;
    void* previous;
    RigidBodyState** state;
    unsigned char attributeHandle[8];
    BodyCollisionPolicy* collisionPolicy;
    unsigned char unknown_88[8];
    union {
        unsigned transform[16];
        float frameBasis[16];
        struct { unsigned field_90; unsigned char pad_94[0x3c]; };
    };
    union {
        float worldDimensions[3];
        struct { unsigned field_d0; unsigned field_d4; unsigned field_d8; };
    };
    unsigned field_dc;
    union {
        float extents[3];
        struct { float field_e0; float field_e4; float field_e8; };
    };
    union { void* field_ec; void* worldCollider; };
    union {
        unsigned inertiaWords[3];
        float pivotOffset[3];
        struct { unsigned char pad_f0[4]; float field_f4; float field_f8; };
    };
    unsigned geometryWord;
    physics::SweepBox* sweepBox;
    unsigned colliderWord;
    union { int field_108; int kind; };
    union { unsigned unknown_10c; float collisionPublicationValue; };
    union {
        RigidBodyList geometryList;
        struct {
            void* field_110; unsigned char pad_114[sizeof(void*)];
            float broadphaseRadius;
#if defined(__i386__)
            void* worldCollisionContext;
#else
            union { unsigned worldCollisionContext; unsigned primitiveCount; };
#endif
        };
    };
    RigidBodyList ownedList;
    unsigned char unknown_130[0x40];
    unsigned char field_170;

    RigidBody* Initialize(RigidBodyParameters* parameters,
                          const RigidBodyConfiguration* configuration);
    static RigidBody* Create(RigidBodyParameters* parameters);
    void Destroy();
    RigidBody* Delete(const unsigned& flags);

    static void BeginSimulationStep();
    static void EndSimulationStep();
    static void SimulateAllEncoded(unsigned stepBits);

    void UpdateBroadphase(int* xCrossings, int* zCrossings);
    void Detach();
    void SetReferenceVector(const unsigned* vector);
    void EnableModeling();
    // Native placement receives the embedded motion interface at +0x48.
    static void NFS_THISCALL PlaceObjectFromMotion(void* motion, void* subject,
                                                  const unsigned* vector);
    bool UpdateCollider();
    bool CanCollideWithWorld();
    bool CanCollideWithGround() const;
    bool IsImmobile() const;
    unsigned CollisionFlags();
    void PublishCollisionState(void* subject, CollisionFrame& output);
    static void NFS_THISCALL PublishCollisionStateEntry(
        RigidBody* body, void* subject, void* unread, CollisionFrame* output);
    RigidBodyDynamics& Dynamics() {
        return *reinterpret_cast<RigidBodyDynamics*>(
            reinterpret_cast<unsigned char*>(this) + offsetof(RigidBody, motionTable));
    }
    RigidBodyMotion& Motion() {
        return *reinterpret_cast<RigidBodyMotion*>(
            reinterpret_cast<unsigned char*>(this) + offsetof(RigidBody, motionTable));
    }

private:
    friend struct BodySimulationEntries;
    void PublishCollisionValue(CollisionFrame& output, const void* record);
    void PublishCollisionPolicy(CollisionFrame& output);
    static void SimulateAllArgument(const unsigned& stepBits);
    struct Allocation;
    static RigidBody* CreateArgument(RigidBodyParameters*& parameters);
    static void AllocateAndConstruct(void*);
    static void ReleaseAllocation(void*);
    friend RigidBody* CreateRigidBody(RigidBodyParameters*);
    struct Lifetime {
        RigidBody* body;
        void* parameters;
        void** configurationCell;
        volatile int stage;
        bool constructing;
    };
    static void Construct(void*);
    static void Destruct(void*);
    static void ReleaseCredit(void*);
    static void ReleaseRemaining(void*);
    RigidBody* InitializeArguments(void* parameters, void*& configuration);
    friend void* NFS_THISCALL Construct_6b59f0(void*, void*, void*);
    void UpdateBroadphaseArguments(int* const& xCrossings, int*& zCrossings);
    friend void NFS_THISCALL UpdateGrid_6b7900(void*, int*, int*);
};
#if defined(__x86_64__)
static_assert(offsetof(RigidBody, broadphaseRadius) ==
              offsetof(RigidBody, geometryList) + offsetof(RigidBodyList, count));
static_assert(offsetof(RigidBody, primitiveCount) ==
              offsetof(RigidBody, geometryList) + offsetof(RigidBodyList, unknown_0c));
#endif
#if defined(__i386__)
static_assert(offsetof(RigidBody, motionTable) == 0x48);
static_assert(offsetof(RigidBody, collisionPublicationValue) == 0x10c);
static_assert(offsetof(RigidBody, collisionTable) == 0x50);
static_assert(offsetof(RigidBody, articulationTable) == 0x58);
static_assert(offsetof(RigidBody, articulationSecondaryTable) == 0x60);
static_assert(offsetof(RigidBody, listedTable) == 0x68);
static_assert(offsetof(RigidBody, next) == 0x70);
static_assert(offsetof(RigidBody, attributeHandle) == 0x7c);
static_assert(offsetof(RigidBody, geometryWord) == 0xfc);
static_assert(offsetof(RigidBody, colliderWord) == 0x104);
static_assert(offsetof(RigidBody, geometryList) == 0x110);
static_assert(offsetof(RigidBody, ownedList) == 0x120);
static_assert(offsetof(RigidBody, field_0) == 0x0);
static_assert(offsetof(RigidBody, field_8) == 0x8);
static_assert(offsetof(RigidBody, field_34) == 0x34);
static_assert(offsetof(RigidBody, field_64) == 0x64);
static_assert(offsetof(RigidBody, field_90) == 0x90);
static_assert(offsetof(RigidBody, state) == 0x78);
static_assert(offsetof(RigidBody, frameBasis) == 0x90);
static_assert(offsetof(RigidBody, pivotOffset) == 0xf0);
static_assert(offsetof(RigidBody, collisionPolicy) == 0x84);
static_assert(offsetof(RigidBody, worldDimensions) == 0xd0);
static_assert(offsetof(RigidBody, worldCollisionContext) == 0x11c);
static_assert(offsetof(RigidBody, sweepBox) == 0x100);
static_assert(offsetof(RigidBody, broadphaseRadius) == 0x118);
static_assert(offsetof(RigidBody, field_d4) == 0xd4);
static_assert(offsetof(RigidBody, field_d8) == 0xd8);
static_assert(offsetof(RigidBody, field_dc) == 0xdc);
static_assert(offsetof(RigidBody, field_e0) == 0xe0);
static_assert(offsetof(RigidBody, field_e4) == 0xe4);
static_assert(offsetof(RigidBody, field_e8) == 0xe8);
static_assert(offsetof(RigidBody, field_ec) == 0xec);
static_assert(offsetof(RigidBody, field_f4) == 0xf4);
static_assert(offsetof(RigidBody, field_f8) == 0xf8);
static_assert(offsetof(RigidBody, field_108) == 0x108);
static_assert(offsetof(RigidBody, field_110) == 0x110);
static_assert(offsetof(RigidBody, field_170) == 0x170);

#endif

static_assert(offsetof(RigidBody, state) - offsetof(RigidBody, motionTable) == offsetof(RigidBodyMotion, state));
static_assert(offsetof(RigidBody, frameBasis) - offsetof(RigidBody, motionTable) == offsetof(RigidBodyMotion, worldTensor));
static_assert(offsetof(RigidBody, pivotOffset) - offsetof(RigidBody, motionTable) == offsetof(RigidBodyMotion, pivotOffset));
static_assert(offsetof(RigidBody, state) - offsetof(RigidBody, motionTable) == offsetof(RigidBodyDynamics, state));
static_assert(offsetof(RigidBody, pivotOffset) - offsetof(RigidBody, motionTable) == offsetof(RigidBodyDynamics, centerOffset));

}  // namespace nfs::car
