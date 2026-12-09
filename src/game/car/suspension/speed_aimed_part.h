#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::car {
struct SpeedAimArguments;
struct ScriptedPlacementArguments;
struct ScriptedMotion;
union __attribute__((may_alias)) PartPoseWord { unsigned word; float scalar; };
struct PartSteeringArguments;
struct CompoundPartSteeringArguments;

// Observed aim and scripted-placement protocol at table 0x008abd88.
// This prefix does not establish allocation size or ownership.
struct __attribute__((may_alias)) SpeedAimedPart {
    unsigned char SetScriptedPose(ScriptedPlacementArguments&);
    void ResetPlacement();
    static unsigned char NFS_THISCALL ScriptedPoseEntry(void*, const float*, unsigned, float);
    static void NFS_THISCALL ResetPlacementEntry(void*);
    void Aim(SpeedAimArguments&);
    static void NFS_THISCALL AimEntry(void*, float, unsigned);
    void SetSteeringAim(PartSteeringArguments&);
    void SetCompoundSteeringAim(CompoundPartSteeringArguments&);
    static void NFS_THISCALL SteeringEntry(void*, float, unsigned);
    static void NFS_THISCALL CompoundSteeringEntry(void*, float, unsigned, unsigned, unsigned);

    unsigned char unk_00[0x44];
    void* volatile rigidBody;
    unsigned char unk_48[4];
    void* volatile resetPart;
    unsigned char unk_50[0x10];
    volatile unsigned unk_60;
    volatile unsigned unk_64;
    unsigned char unk_68[4];
    volatile unsigned resetWord6c;
    volatile unsigned char unk_70;
    volatile unsigned char unk_71;
    unsigned char unk_72[2];
    volatile PartPoseWord correctionLimit;
    volatile PartPoseWord scriptedPose[16];
    volatile unsigned requestWord;
    volatile unsigned unk_bc;
    volatile float aimedAngle;
    volatile unsigned unk_c4;
    volatile unsigned steeringRequest;
    volatile unsigned unk_cc;
    volatile float steeringAngle;
    volatile unsigned unk_d4;
    volatile unsigned compoundFourth;
    volatile unsigned compoundSecond;
    volatile unsigned compoundThird;
    volatile unsigned unk_e4;
    volatile float compoundAngle;
    volatile unsigned unk_ec;

private:
    unsigned char SnapScriptedPose(const float* matrix);
    void CalculateScriptedMotion(const float* matrix, ScriptedPlacementArguments&, ScriptedMotion&);
    void PublishScriptedMotion(const float* matrix, const ScriptedMotion&);
    void CorrectScriptedOrientation();
    void GatherBodyDirection(void* heldOwner, float* direction);
    void PublishAim(SpeedAimArguments&, bool reversed, unsigned angle);
    void CalculateSteeringAim(volatile unsigned& actual, void* heldOwner, volatile float& output);
};
static_assert(offsetof(SpeedAimedPart, rigidBody) == 0x44);
static_assert(offsetof(SpeedAimedPart, resetPart) == 0x4c);
static_assert(offsetof(SpeedAimedPart, unk_60) == 0x60);
static_assert(offsetof(SpeedAimedPart, unk_64) == 0x64);
static_assert(offsetof(SpeedAimedPart, resetWord6c) == 0x6c);
static_assert(offsetof(SpeedAimedPart, unk_70) == 0x70);
static_assert(offsetof(SpeedAimedPart, unk_71) == 0x71);
static_assert(offsetof(SpeedAimedPart, correctionLimit) == 0x74);
static_assert(offsetof(SpeedAimedPart, scriptedPose) == 0x78);
static_assert(offsetof(SpeedAimedPart, requestWord) == 0xb8);
static_assert(offsetof(SpeedAimedPart, unk_bc) == 0xbc);
static_assert(offsetof(SpeedAimedPart, aimedAngle) == 0xc0);
static_assert(offsetof(SpeedAimedPart, unk_c4) == 0xc4);
static_assert(offsetof(SpeedAimedPart, steeringRequest) == 0xc8);
static_assert(offsetof(SpeedAimedPart, unk_cc) == 0xcc);
static_assert(offsetof(SpeedAimedPart, steeringAngle) == 0xd0);
static_assert(offsetof(SpeedAimedPart, unk_d4) == 0xd4);
static_assert(offsetof(SpeedAimedPart, compoundFourth) == 0xd8);
static_assert(offsetof(SpeedAimedPart, compoundSecond) == 0xdc);
static_assert(offsetof(SpeedAimedPart, compoundThird) == 0xe0);
static_assert(offsetof(SpeedAimedPart, unk_e4) == 0xe4);
static_assert(offsetof(SpeedAimedPart, compoundAngle) == 0xe8);
static_assert(offsetof(SpeedAimedPart, unk_ec) == 0xec);
static_assert(sizeof(SpeedAimedPart) == 0xf0);
}  // namespace nfs::car
