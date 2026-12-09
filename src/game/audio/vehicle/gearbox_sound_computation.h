#pragma once
#include "game/audio/curves/range_curve.h"
#include "game/audio/curves/gain_curve_tables.h"
#include "game/audio/vehicle/shift_sound_controller.h"
namespace nfs::audio {
enum class GearboxVoiceKind { Shift, Brake, Extra, Attribute, Disengage, SecondDisengage, Whine };
struct GearboxVoice { void* inner; int parameters[9]; };
struct GearboxSoundTelemetry { float rpm, whineSpan; int volume, engineRunning; };
struct GearboxSoundSettings { int inGearScale, outOfGearScale; };
class GearboxSoundServices {
public:
    virtual bool MasterEnabled() = 0;
    // Attribute lookup includes the original default-value fallback.
    virtual int AttributeWeight() = 0;
    virtual const unsigned* PackedParameters() = 0;
    virtual bool VolumeEnabled() = 0;
    virtual GearboxVoice* AllocateVoice(GearboxVoiceKind) = 0;
    virtual int Submit(GearboxVoiceKind, GearboxVoice&) = 0;
    virtual void Request(GearboxVoiceKind) = 0;
    virtual unsigned ReadClaims(GearboxVoice&) = 0;
    virtual void Release(GearboxVoice*) = 0;
    virtual void Publish(GearboxVoiceKind, GearboxVoice&) = 0;
    virtual bool Paused() = 0;
    virtual ~GearboxSoundServices() = default;
};
struct GearboxSoundRuntime {
    ShiftSoundController* shifting;
    GearboxSoundTelemetry* telemetry;
    GearboxSoundSettings* settings;
    GearboxSoundServices* services;
    RangeCurve* curve;
    const GainCurveStorage* gains;
    int* output;
    GearboxVoice* shiftVoice;
    GearboxVoice* brakeVoice;
    GearboxVoice* extraVoice;
    GearboxVoice* attributeVoice;
    GearboxVoice* disengageVoice;
    GearboxVoice* secondDisengageVoice;
    GearboxVoice* whineVoice;
};
void PlayGearboxShift(GearboxSoundRuntime&);
void PlayGearboxAttributeShift(GearboxSoundRuntime&);
void PlayGearboxDisengage(GearboxSoundRuntime&, bool second);
void PlayGearboxWhine(GearboxSoundRuntime&);
void PlayGearboxBrake(GearboxSoundRuntime&);
void BuildGearboxExtraVoice(GearboxSoundRuntime&);
void UpdateGearboxSound(GearboxSoundRuntime&);
void PublishGearboxLimit(GearboxSoundRuntime&);
void SilenceGearboxVoices(GearboxSoundRuntime&);
void ReleaseGearboxVoices(GearboxSoundRuntime&);
}
