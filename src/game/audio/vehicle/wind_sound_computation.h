#pragma once
#include "game/audio/vehicle/pitch_curve.h"
namespace nfs::audio {
struct WindSoundVoice { void* inner; int parameters[14]; };
struct WindSoundTelemetry { float velocity[3]; float position[3]; float direction[2]; };
class WindSoundServices {
public:
    virtual unsigned ReadClock() = 0;
    virtual float TickerScale() = 0;
    virtual void InitializeTicker(float span) = 0;
    virtual bool CameraPresent() = 0;
    virtual WindSoundTelemetry& Telemetry() = 0;
    virtual float MinimumBlend() = 0;
    virtual const unsigned* Levels() = 0;
    virtual bool VolumeGate() = 0;
    virtual void ReadClaims(WindSoundVoice&) = 0;
    virtual void* Publish(WindSoundVoice&) = 0;
    virtual ~WindSoundServices() = default;
};
struct WindSoundRuntime {
    unsigned char enabled;
    float elapsed;
    unsigned stamp;
    float blend;
    int master;
    int firstDirection;
    int secondDirection;
    int distance;
    float firstPosition[3];
    float secondPosition[3];
    WindSoundVoice* driver;
    WindSoundServices* services;
    PitchCurveTables pitchTables;
};
void UpdateWindSound(WindSoundRuntime&);
void* PublishWindSound(WindSoundRuntime&);
}
