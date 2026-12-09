#pragma once
#include "game/car/suspension/suspension_wheel_forces.h"
namespace nfs::car {
struct ProgressiveWheelPassContext;
struct ProgressiveWheelRuntime;
struct AckermanAxle;
struct RacerSteeringContext;
struct WorldCollisionEvent;
struct SimpleSuspensionCollisionContext {
    const float* position;
    const float* forward;
    const float* right;
    const float* dimensions;
};
namespace wheel_forces { struct AxleResponseAttributes; struct LandingAttributes; }
// Proven force-pass views of existing behaviours, not new lifetime owners.
struct __attribute__((may_alias)) SimpleWheelSuspension {
#if defined(__i386__)
    unsigned char unk_00[0xb4];
    wheel_forces::LandingAttributes* volatile landing;
    unsigned char unk_b8[0x10];
    wheel_forces::AxleResponseAttributes* volatile attributes;
    unsigned char unk_cc[0x1c];
    void* volatile body;
    unsigned char unk_ec[0xc];
    void* volatile tractionSource;
    unsigned char unk_fc[0x18];
    volatile unsigned loadedWheels;
    unsigned char unk_118[0x14];
    wheel_forces::Wheel* volatile wheels[4];
#else
    wheel_forces::LandingAttributes* volatile landing;
    wheel_forces::AxleResponseAttributes* volatile attributes;
    volatile unsigned loadedWheels;
    wheel_forces::Wheel* volatile wheels[4];
    const AckermanAxle* volatile axle;
    const volatile float* volatile steeringGain;
    volatile float steeringDegrees;
    union { volatile float collisionResponse; volatile unsigned collisionResponseBits; };
    volatile unsigned steeringOuterWord,steeringInnerWord;
    ProgressiveWheelRuntime* volatile runtime;
    void BuildSteeringDirections(ChassisState&,float*,float*);
    void OnCollision(const WorldCollisionEvent&,const SimpleSuspensionCollisionContext&);
#endif
    void SolveWheelForces(ChassisState& state);
    static void NFS_THISCALL SolveWheelForcesEntry(void*, void*);
private:
    void PrepareForces(ProgressiveWheelPassContext&);
    void SolveContact(ProgressiveWheelPassContext&, unsigned);
    void ResolveForces(ProgressiveWheelPassContext&);
};
struct __attribute__((may_alias)) RacerWheelSuspension {
#if defined(__i386__)
    unsigned char unk_00[0x48];
    void* volatile heightOwner;
    volatile unsigned wheelListTable;
    unsigned char unk_50[0x50];
    wheel_forces::LandingAttributes* volatile landing;
    unsigned char unk_a4[0x24];
    wheel_forces::AxleResponseAttributes* volatile attributes;
    unsigned char unk_cc[0x1c];
    void* volatile body;
    unsigned char unk_ec[0x10];
    volatile unsigned loadedWheels;
    unsigned char unk_100[0xb4];
    wheel_forces::Wheel* volatile wheels[4];
#else
    wheel_forces::LandingAttributes* volatile landing;
    wheel_forces::AxleResponseAttributes* volatile attributes;
    volatile unsigned loadedWheels;
    wheel_forces::Wheel* volatile wheels[4];
    RacerSteeringContext* volatile steering;
    ProgressiveWheelRuntime* volatile runtime;
#endif
    void SolveWheelForces(ChassisState& state);
    static void NFS_THISCALL SolveWheelForcesEntry(void*, void*);
private:
    wheel_forces::Wheel* WheelAt(unsigned index);
    void PrepareForces(ProgressiveWheelPassContext&);
    void SolveContact(ProgressiveWheelPassContext&, unsigned);
    void ResolveForces(ProgressiveWheelPassContext&);
};
#if defined(__i386__)
static_assert(offsetof(SimpleWheelSuspension, landing)==0xb4);
static_assert(offsetof(SimpleWheelSuspension, attributes)==0xc8);
static_assert(offsetof(SimpleWheelSuspension, body)==0xe8);
static_assert(offsetof(SimpleWheelSuspension, tractionSource)==0xf8);
static_assert(offsetof(SimpleWheelSuspension, loadedWheels)==0x114);
static_assert(offsetof(SimpleWheelSuspension, wheels)==0x12c);
static_assert(sizeof(SimpleWheelSuspension)==0x13c);
static_assert(offsetof(RacerWheelSuspension, heightOwner)==0x48);
static_assert(offsetof(RacerWheelSuspension, wheelListTable)==0x4c);
static_assert(offsetof(RacerWheelSuspension, landing)==0xa0);
static_assert(offsetof(RacerWheelSuspension, attributes)==0xc8);
static_assert(offsetof(RacerWheelSuspension, body)==0xe8);
static_assert(offsetof(RacerWheelSuspension, loadedWheels)==0xfc);
static_assert(offsetof(RacerWheelSuspension, wheels)==0x1b4);
static_assert(sizeof(RacerWheelSuspension)==0x1c4);
#endif
} // namespace nfs::car
