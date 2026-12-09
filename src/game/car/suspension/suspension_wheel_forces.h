#pragma once
#include "core/original.h"
#include "game/car/suspension/chassis_state.h"
#include "game/car/suspension/wheel_force_values.h"
namespace nfs::math { struct TyreForceTables; }
namespace nfs::car {
struct WheelContactEnvironment;
struct DirectWheelSetup {
    virtual ~DirectWheelSetup()=default;
    virtual unsigned WheelCount()=0;
    virtual WheelContactEnvironment& Contact(unsigned wheel)=0;
    virtual const math::TyreForceTables& Tyre(unsigned wheel)=0;
    virtual float MinimumUpness()=0;
};
struct DirectWheelRuntime:DirectWheelSetup {
    virtual void Resolve(const float* force,const float* torque)=0;
    virtual void Lift(float distance)=0;
};
struct WheelForcePassContext;
struct SteeringDirectionFrame;
struct SteeringDirectionArguments {
    const ChassisState* volatile state;
    float* volatile scratch;
    float* volatile output;
};
namespace wheel_forces { struct Wheel; struct AxleAttributes; }
// Observed force-pass prefixes only. Other methods retain ownership/lifetime.
struct __attribute__((may_alias)) DirectWheelSuspension {
#if defined(__i386__)
    unsigned char unk_00[0x4c];
    volatile unsigned wheelListTable;
    unsigned char unk_50[0x70];
    wheel_forces::AxleAttributes* volatile attributes;
    unsigned char unk_c4[8];
    void* volatile body;
    unsigned char unk_d0[0x10];
    volatile unsigned loadedWheels;
    unsigned char unk_e4[0x10];
    wheel_forces::Wheel* volatile wheels[4];
#else
    wheel_forces::AxleAttributes* volatile attributes;
    void* volatile body;
    volatile unsigned loadedWheels;
    wheel_forces::Wheel* volatile wheels[4];
    DirectWheelRuntime* runtime;
#endif
    void SolveWheelForces(ChassisState& state);
    static void NFS_THISCALL SolveWheelForcesEntry(void*, void*);
private:
    void PrepareForces(WheelForcePassContext&);
    void SolveContact(WheelForcePassContext&, unsigned);
    void ResolveForces(WheelForcePassContext&);
};
struct __attribute__((may_alias)) SteeredWheelSuspension {
#if defined(__i386__)
    unsigned char unk_00[0x4c];
    volatile unsigned wheelListTable;
    unsigned char unk_50[0x70];
    wheel_forces::AxleAttributes* volatile attributes;
    unsigned char unk_c4[0x1c];
    void* volatile body;
    unsigned char unk_e4[0xc];
    volatile float steeringAngleDegrees;
    volatile unsigned loadedWheels;
    volatile float steeringAngleScale;
    wheel_forces::SteeredWheel* volatile wheels[4];
#else
    wheel_forces::AxleAttributes* volatile attributes;
    volatile float steeringAngleDegrees;
    volatile unsigned loadedWheels;
    volatile float steeringAngleScale;
    wheel_forces::SteeredWheel* volatile wheels[4];
    DirectWheelRuntime* volatile runtime;
    float* BuildSteeringDirection(SteeringDirectionArguments&);
#endif
#if defined(__i386__)
    float* BuildSteeringDirection(const volatile unsigned* originalWords);
    __attribute__((force_align_arg_pointer)) static float* BuildSteeringDirectionBorrowed(SteeredWheelSuspension*, const volatile unsigned*);
#endif
    static float* NFS_THISCALL BuildSteeringDirectionEntry(void*, const void*, float*, float*);

    void SolveWheelForces(ChassisState& state);
    static void NFS_THISCALL SolveWheelForcesEntry(void*, void*);
private:
#if defined(__i386__)
    void PrepareSteeringVector(const volatile unsigned*, SteeringDirectionFrame&);
    static float* PublishSteeringDirection(const volatile unsigned*, float*);
#endif
    void PrepareForces(WheelForcePassContext&);
    void SolveContact(WheelForcePassContext&, unsigned);
    void ResolveForces(WheelForcePassContext&);
};
#if defined(__i386__)
static_assert(offsetof(DirectWheelSuspension, wheelListTable)==0x4c);
static_assert(offsetof(DirectWheelSuspension, attributes)==0xc0);
static_assert(offsetof(DirectWheelSuspension, body)==0xcc);
static_assert(offsetof(DirectWheelSuspension, loadedWheels)==0xe0);
static_assert(offsetof(DirectWheelSuspension, wheels)==0xf4);
static_assert(sizeof(DirectWheelSuspension)==0x104);
static_assert(offsetof(SteeredWheelSuspension, wheelListTable)==0x4c);
static_assert(offsetof(SteeredWheelSuspension, attributes)==0xc0);
static_assert(offsetof(SteeredWheelSuspension, body)==0xe0);
static_assert(offsetof(SteeredWheelSuspension, steeringAngleDegrees)==0xf0);
static_assert(offsetof(SteeredWheelSuspension, loadedWheels)==0xf4);
static_assert(offsetof(SteeredWheelSuspension, steeringAngleScale)==0xf8);
static_assert(offsetof(SteeredWheelSuspension, wheels)==0xfc);
static_assert(sizeof(SteeredWheelSuspension)==0x10c);
#endif
} // namespace nfs::car
