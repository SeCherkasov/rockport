#pragma once
#include "game/audio/controllers/physics_sound_computation.h"
#include "game/audio/vehicle/pitch_curve.h"
namespace nfs::audio {
struct __attribute__((may_alias)) SkidRecord {
    void* inner;
    int parameters[22];
};
struct __attribute__((may_alias)) SkidOutputs { int front, rear, frontCopy, combined; };
struct SkidSoundTelemetry {
    PhysicsSoundTelemetry motion;
    float wheelFront;
    float wheelRear;
};
struct SkidSoundSettings {
    float pairs[6][2];
    unsigned char firstEnabled;
    unsigned char secondEnabled;
};
class SkidSoundServices {
public:
    virtual const unsigned* Levels() = 0;
    virtual bool VolumeGate() = 0;
    virtual const unsigned* SurfaceAttribute(unsigned wheel) = 0;
    virtual SkidSoundTelemetry& Telemetry() = 0;
    virtual SkidSoundSettings& Settings() = 0;
    virtual void Publish(SkidRecord&) = 0;
    virtual ~SkidSoundServices() = default;
};
struct SkidSoundRuntime {
    unsigned char enabled;
    SkidRecord* record;
    SkidOutputs* outputs;
    SkidSoundServices* services;
    PitchCurveTables pitchTables;
};
void UpdateSkidSound(SkidSoundRuntime&);
void PublishSkidSound(SkidSoundRuntime&);
}
