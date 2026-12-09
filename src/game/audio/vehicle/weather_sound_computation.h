#pragma once
#include "game/audio/controllers/physics_sound_computation.h"
namespace nfs::audio {
struct __attribute__((may_alias)) WindWeatherRecord {
    void* inner;
    int volume;
    unsigned unk_08;
    unsigned rate;
    unsigned word10;
};
struct WindWeatherRuntime;
class WindWeatherServices {
public:
    virtual void Prepare(WindWeatherRuntime&) = 0;
    virtual PhysicsSoundTelemetry& Telemetry() = 0;
    virtual const unsigned* Levels() = 0;
    virtual void Publish(WindWeatherRecord&) = 0;
    virtual ~WindWeatherServices() = default;
};
struct WindWeatherRuntime {
    WindWeatherRecord* record;
    RangeCurve* gainCurve;
    float gain;
    WindWeatherServices* services;
};
void UpdateWindWeatherSound(WindWeatherRuntime&);
void PublishWindWeatherSound(WindWeatherRuntime&);
}
