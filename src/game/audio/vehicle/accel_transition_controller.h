#if defined(__x86_64__)
#pragma once
#include "game/audio/vehicle/accel_transition_computation.h"
namespace nfs::audio {
struct ShiftSoundController;
struct AccelTransitionController : AccelTransitionRuntime {
    void BindShift(ShiftSoundController&);
    void BindEngineState(EngineSoundStateSource& output) {BindAccelerationTransition(*this,output);}
    void BeginAcceleration(); void BeginIdle();
    bool CanBeginAcceleration(); bool CanBeginIdle(); bool CanPlayEngineOff();
    void UpdateRpm(unsigned); void UpdateTorque(unsigned);
    void AdvanceTransitions(volatile unsigned&); void Update(const volatile unsigned&);
};
}
#else
#pragma once
#include <cstddef>
#include "game/audio/controllers/sound_controller.h"
#include "game/audio/curves/interpolation_line.h"

namespace nfs::audio {
struct ShiftSoundController;
enum class AccelTransitionState : unsigned {
    Inactive, Acceleration, IdleRise, IdleSettle, Release
};

// SFXCTL_AccelTrans: native allocation 0x98, table 0x00896c84.
struct __attribute__((may_alias)) AccelTransitionController {
    SoundController base;
    unsigned char unk_20[4];
    void* sourceInterface;
    void* mixer;
    ShiftSoundController* shifting;
    InterpolationLine rpm;
    InterpolationLine gain;
    InterpolationLine torque;
    AccelTransitionState state;
    float lastBeginTime;
    unsigned char grounded;
    unsigned char wasGrounded;
    unsigned char unk_8e[2];
    void* attributes;
    unsigned char unk_94;
    unsigned char unk_95[3];

    AccelTransitionController* Construct();
    void Destroy();
    static AccelTransitionController* Delete(
        AccelTransitionController* sound, const volatile unsigned char& flags)
        __attribute__((noipa));
    void* AttachSource(unsigned* source);
    void KeepEmitter(void* emitter);
    void Reset();
    static unsigned EmitterKind(unsigned index);
    void BeginAcceleration();
    void BeginIdle();
    bool CanBeginAcceleration();
    bool CanBeginIdle();
    bool CanPlayEngineOff();
    void UpdateRpm(unsigned stepWord);
    void UpdateTorque(unsigned stepWord);
    void AdvanceTransitions(volatile unsigned& argument);
    void Update(const volatile unsigned& stepWord);
};
static_assert(sizeof(AccelTransitionController) == 0x98);
static_assert(offsetof(AccelTransitionController, sourceInterface) == 0x24);
static_assert(offsetof(AccelTransitionController, mixer) == 0x28);
static_assert(offsetof(AccelTransitionController, shifting) == 0x2c);
static_assert(offsetof(AccelTransitionController, rpm) == 0x30);
static_assert(offsetof(AccelTransitionController, gain) == 0x4c);
static_assert(offsetof(AccelTransitionController, torque) == 0x68);
static_assert(offsetof(AccelTransitionController, state) == 0x84);
static_assert(offsetof(AccelTransitionController, lastBeginTime) == 0x88);
static_assert(offsetof(AccelTransitionController, grounded) == 0x8c);
static_assert(offsetof(AccelTransitionController, wasGrounded) == 0x8d);
static_assert(offsetof(AccelTransitionController, attributes) == 0x90);
static_assert(offsetof(AccelTransitionController, unk_94) == 0x94);
}  // namespace nfs::audio
#endif
