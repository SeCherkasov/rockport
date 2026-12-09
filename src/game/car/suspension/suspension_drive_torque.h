#pragma once

#include "game/car/suspension/chassis_state.h"

namespace nfs::car {
namespace drive_torque {
struct Wheel;
struct Attributes;
struct AxleContext;
struct Differential;
}
struct __attribute__((may_alias)) DriveTorqueArguments {
    const ChassisState* volatile state;
};
#if defined(__i386__)
static_assert(sizeof(DriveTorqueArguments) == 4);
#endif

// Borrowed views of the drive-force portions of the existing behaviours.
// The owning suspension layout and lifetime remain unchanged.
struct __attribute__((may_alias)) RacerDriveTorque {
#if defined(__i386__)
    unsigned char unk_00[0xdc];
    drive_torque::Attributes* volatile attributes;
    unsigned char unk_e0[0x10];
    void* volatile transmission;
    unsigned char unk_f4[0x18];
    volatile unsigned burnout;
    unsigned char unk_110[4];
    ChassisStateScalar burnoutTraction;
    unsigned char unk_118[0x9c];
    drive_torque::Wheel* volatile wheels[4];
#else
    drive_torque::Attributes* volatile attributes;
    void* volatile transmission;
    volatile unsigned burnout;
    ChassisStateScalar burnoutTraction;
    drive_torque::Wheel* volatile wheels[4];
#endif

    void Distribute(DriveTorqueArguments& arguments);
    static void NFS_THISCALL DistributeEntry(void*, void*);
private:
    void SplitCentre(drive_torque::Differential& centre);
    void PrepareAxle(drive_torque::AxleContext&, unsigned axle,
                     const drive_torque::Differential& centre);
    void ApplyTraction(drive_torque::AxleContext&, DriveTorqueArguments&);
    void PublishAxle(const drive_torque::AxleContext&, unsigned axle);
};
struct __attribute__((may_alias)) TrafficDriveTorque {
#if defined(__i386__)
    unsigned char unk_00[0xd4];
    drive_torque::Attributes* volatile attributes;
    unsigned char unk_d8[0x14];
    void* volatile transmission;
    unsigned char unk_f0[0xc];
    drive_torque::Wheel* volatile wheels[4];
#else
    drive_torque::Attributes* volatile attributes;
    void* volatile transmission;
    drive_torque::Wheel* volatile wheels[4];
#endif

    void Distribute();
    static void NFS_THISCALL DistributeEntry(void*, void*);
};
#if defined(__i386__)
static_assert(offsetof(RacerDriveTorque, attributes) == 0xdc);
static_assert(offsetof(RacerDriveTorque, transmission) == 0xf0);
static_assert(offsetof(RacerDriveTorque, burnout) == 0x10c);
static_assert(offsetof(RacerDriveTorque, burnoutTraction) == 0x114);
static_assert(offsetof(RacerDriveTorque, wheels) == 0x1b4);
static_assert(sizeof(RacerDriveTorque) == 0x1c4);
static_assert(offsetof(TrafficDriveTorque, attributes) == 0xd4);
static_assert(offsetof(TrafficDriveTorque, transmission) == 0xec);
static_assert(offsetof(TrafficDriveTorque, wheels) == 0xfc);
static_assert(sizeof(TrafficDriveTorque) == 0x10c);
#endif
}  // namespace nfs::car
