#pragma once
#include "core/original.h"
#include "game/car/effects/car_wheel_effects.h"
#include <cstddef>

namespace nfs::car {
struct __attribute__((may_alias)) WheelFrameInput {
    unsigned unk_00;
    float travel[4];
    float spinRate[4];
    float lateralSlip[4];
    float forwardSlip[4];
    unsigned char unk_44[8];
    unsigned loadedMask;
    unsigned char unk_50[0x38];
    volatile float roughness;
    unsigned markingMask;
};
static_assert(offsetof(WheelFrameInput, spinRate) == 0x14);
static_assert(offsetof(WheelFrameInput, loadedMask) == 0x4c);
static_assert(offsetof(WheelFrameInput, roughness) == 0x88);
static_assert(offsetof(WheelFrameInput, markingMask) == 0x8c);
struct __attribute__((may_alias)) WheelFrameArguments {
    unsigned stepBits;
    unsigned spreadBits;
    WheelFrameInput* frame;
};
static_assert(sizeof(WheelFrameArguments) == 12);
struct WheelMatrix { unsigned words[16]; };
struct WheelPlacement { float x, y, z, unk_0c; };
struct __attribute__((may_alias)) WheelRenderState {
    unsigned char unk_00[0x10];
    float previous[4];
    unsigned char unk_20[0x3c];
    unsigned stripEmitter;
    float current[4];
    float ground[3];
    unsigned unk_7c;
    float turn;
    CarWheelEffects* Effects() { return reinterpret_cast<CarWheelEffects*>(this); }
};
static_assert(offsetof(WheelRenderState, stripEmitter) == 0x5c);
static_assert(offsetof(WheelRenderState, current) == 0x60);
static_assert(offsetof(WheelRenderState, turn) == 0x80);
struct WheelRenderInfo {
    unsigned char unk_00[0x17cc];
    unsigned char marked[4];
};

// The wheel-facing prefix of CarRenderConn. Other render responsibilities
// keep their existing views; this adds no constructors or storage ownership.
struct __attribute__((may_alias)) VehicleWheelFrame {
    void UpdateIncoming(volatile WheelFrameArguments& arguments);

    unsigned char unk_00[0x14];
    unsigned char roughnessAttribute[8];
    unsigned char* wheelAttributes;
    unsigned char unk_20[0x18];
    const float* velocity;
    unsigned char unk_3c[8];
    WheelRenderInfo* renderInfo;
    unsigned char unk_48[0x1c];
    void* collider;
    unsigned char unk_68[0xc];
    WheelRenderState* wheels[4];
    unsigned char unk_84[0xc];
    WheelPlacement placement[4];
    float radius[4];
    float restingTravel[4];
    unsigned char unk_f0[0x40];
    WheelMatrix pose[4];
    WheelMatrix spun[4];
    WheelMatrix world;
    unsigned char unk_370[8];
    float bumpOffset[3];
    float rearOffset[3];
    unsigned char unk_390[0x10];
    float phase;
    unsigned char unk_3a4[0x14];
    float maximumTurn;
    unsigned char unk_3bc[0xc];
    unsigned requiredContacts;
    unsigned activeContacts;
    float contactSpeed;
    unsigned char unk_3d4[8];
    float steering[2];
    unsigned char unk_3e4[0x14];
    unsigned weatherFlags;
private:
    struct Waves;
    struct Wheel;
    Waves PrepareWaves(WheelFrameInput& input);
    bool EffectsAllowed(float ceiling);
    void PreparePose(Wheel&, WheelFrameInput&, volatile WheelFrameArguments&, const Waves&);
    void UpdateContact(Wheel&, WheelFrameInput&, bool settled, WheelRenderInfo*);
    void UpdateTrails(Wheel&, WheelFrameInput&, volatile WheelFrameArguments&, bool settled);
    static void CommitHistory(WheelRenderState&);
};
static_assert(offsetof(VehicleWheelFrame, wheelAttributes) == 0x1c);
static_assert(offsetof(VehicleWheelFrame, velocity) == 0x38);
static_assert(offsetof(VehicleWheelFrame, renderInfo) == 0x44);
static_assert(offsetof(VehicleWheelFrame, collider) == 0x64);
static_assert(offsetof(VehicleWheelFrame, wheels) == 0x74);
static_assert(offsetof(VehicleWheelFrame, placement) == 0x90);
static_assert(offsetof(VehicleWheelFrame, radius) == 0xd0);
static_assert(offsetof(VehicleWheelFrame, restingTravel) == 0xe0);
static_assert(offsetof(VehicleWheelFrame, pose) == 0x130);
static_assert(offsetof(VehicleWheelFrame, spun) == 0x230);
static_assert(offsetof(VehicleWheelFrame, world) == 0x330);
static_assert(offsetof(VehicleWheelFrame, bumpOffset) == 0x378);
static_assert(offsetof(VehicleWheelFrame, rearOffset) == 0x384);
static_assert(offsetof(VehicleWheelFrame, phase) == 0x3a0);
static_assert(offsetof(VehicleWheelFrame, maximumTurn) == 0x3b8);
static_assert(offsetof(VehicleWheelFrame, requiredContacts) == 0x3c8);
static_assert(offsetof(VehicleWheelFrame, activeContacts) == 0x3cc);
static_assert(offsetof(VehicleWheelFrame, contactSpeed) == 0x3d0);
static_assert(offsetof(VehicleWheelFrame, steering) == 0x3dc);
static_assert(offsetof(VehicleWheelFrame, weatherFlags) == 0x3f8);
static_assert(sizeof(VehicleWheelFrame) == 0x3fc);
void NFS_THISCALL UpdateVehicleWheelFrame(VehicleWheelFrame*, float, float, WheelFrameInput*);
}  // namespace nfs::car
