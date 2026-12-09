#pragma once
#include "game/audio/vehicle/vehicle_effect_services.h"
#include "game/audio/vehicle/pitch_curve.h"
#include "game/audio/state/listener_selection.h"
namespace nfs::audio {
struct HelicopterSoundFrame { bool active; float speed, distance; int rotation; };
struct HelicopterSoundOwner { float axis[3], position[3], velocity[3], level; unsigned char active; };
struct HelicopterControllerRuntime {
    HelicopterSoundOwner* owner;
    float position[3], axis[3], velocity[3];
    HelicopterSoundFrame frame;
    ListenerSelectionSource listeners;
};
void UpdateHelicopterController(HelicopterControllerRuntime&);
struct HelicopterEffectRuntime {
    VehicleEffectVoice* voice;
    HelicopterSoundFrame* helicopter;
    const unsigned* levels;
    unsigned* dirty;
    VehicleEffectServices* services;
    PitchCurveTables pitchTables;
    union {
        int initial[12];
        struct { int unk_28, unk_2c, unk_30, unk_34, unk_38, speed, distance, unk_44, unk_48, unk_4c, unk_50, rotation; };
    };
};
void CreateHelicopterEffectVoice(HelicopterEffectRuntime&);
void UpdateHelicopterEffect(HelicopterEffectRuntime&);
}
