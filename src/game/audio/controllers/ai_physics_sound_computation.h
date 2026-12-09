#pragma once
#include "game/audio/controllers/physics_sound_computation.h"
#include "game/audio/state/sound_state_computation.h"
namespace nfs::audio {
struct AIPhysicsSource {
    unsigned mode;
    bool pursuit;
    int transmission;
    int gearLimit;
    float divisor;
    unsigned state74;
    unsigned state248;
};
struct AIPhysicsRpmProfile { const float* levels; float scale; float idle; };
struct AIPhysicsSoundRuntime {
    PhysicsSoundRuntime physics;
    AIPhysicsSource* source;
    SoundStateRuntime stateManager;
    unsigned char shifting;
    float acceleration;
    float rpmVariation;
    short phaseAngle;
    float phaseModulation;
    int gearChanges;
    int stableGearCount;
    float response;
    float rpmStep;
    const float* elapsed;
    unsigned* randomSeed;
    AIPhysicsRpmProfile rpmProfiles[3];
    const float* downshiftLevels;
    bool raceCurve;
    bool alternateCurve;
};
math::Calculation GenerateAIPhysicsRPMDelta(AIPhysicsSoundRuntime&);
void UpdateAIPhysicsAcceleration(AIPhysicsSoundRuntime&);
int AIPhysicsGearFromSpeed(AIPhysicsSoundRuntime&);
void UpdateAIPhysicsGear(AIPhysicsSoundRuntime&);
void UpdateAIPhysicsRPM(AIPhysicsSoundRuntime&);
void UpdateAIPhysicsTorque(AIPhysicsSoundRuntime&);
void UpdateAIPhysicsSound(AIPhysicsSoundRuntime&,volatile unsigned& incomingWord);
}
