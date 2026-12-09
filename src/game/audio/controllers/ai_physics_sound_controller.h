#pragma once
#if defined(__x86_64__)
#include "game/audio/controllers/ai_physics_sound_computation.h"
namespace nfs::audio {
struct AIPhysicsSoundController : AIPhysicsSoundRuntime {
    void Update(volatile unsigned&);
    math::Calculation GenerateRPMDelta();
    void UpdateAcceleration();
    int GearFromSpeed();
    void UpdateGear();
    void UpdateRPM();
    void UpdateTorque();
};
}
#else
#include "game/audio/controllers/physics_sound_controller.h"
#include "game/audio/state/sound_state_manager.h"

namespace nfs::audio {
// Native table896D2C, factory4C8A20 size28C; Physics occupies the prefix.
struct __attribute__((may_alias)) AIPhysicsSoundController {
    PhysicsSoundController physics;
    void* modeSource;
    SoundStateManager stateManager;
    unsigned char unk_268;
    unsigned char shifting;
    unsigned char unk_26a[2];
    float acceleration;
    float rpmVariation;
    short phaseAngle;
    unsigned short unk_276;
    float phaseModulation;
    int gearChanges;
    int stableGearCount;
    float response;
    float rpmStep;

    AIPhysicsSoundController* Construct();
    void Destroy();
    AIPhysicsSoundController* Delete(const volatile unsigned& flags);
    unsigned AttachSource(unsigned* source);
    void Configure();
    void RememberModeSource(void* source);
    static unsigned ClassifySource(unsigned flag);
    void Update(volatile unsigned& incomingWord);
    long double GenerateRPMDelta();
    void UpdateAcceleration();
    int GearFromSpeed();
    void UpdateGear();
    void UpdateRPM();
    void UpdateTorque();

private:
    void RecordRoadSpeed();
    bool DispatchScript(unsigned heldStep);
    void PublishSound(volatile unsigned& incomingWord);
    float StateAcceleration() const;
};
static_assert(sizeof(AIPhysicsSoundController) == 0x28c);
static_assert(offsetof(AIPhysicsSoundController, modeSource) == 0xd0);
static_assert(offsetof(AIPhysicsSoundController, stateManager) == 0xd4);
static_assert(offsetof(AIPhysicsSoundController, stateManager) +
              offsetof(SoundStateManager, triggers) + 2 * sizeof(SoundStateTrigger) +
              offsetof(SoundStateTrigger, samples) + offsetof(math::Average, mean) == 0x190);
static_assert(offsetof(AIPhysicsSoundController, shifting) == 0x269);
static_assert(offsetof(AIPhysicsSoundController, acceleration) == 0x26c);
static_assert(offsetof(AIPhysicsSoundController, phaseAngle) == 0x274);
static_assert(offsetof(AIPhysicsSoundController, stableGearCount) == 0x280);
static_assert(offsetof(AIPhysicsSoundController, rpmStep) == 0x288);
}  // namespace nfs::audio
#endif
