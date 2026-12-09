#pragma once
#include "game/audio/vehicle/weather_sound_computation.h"
#if defined(__x86_64__)
namespace nfs::audio {
struct WindWeatherSound : WindWeatherRuntime { void Update(); void Publish(); };
}
#else

#include <cstddef>

namespace nfs::audio {
// CARSFX_WindWeather, table89945C, factory4F7C60/38h bytes.
struct __attribute__((may_alias)) WindWeatherSound {
    unsigned table;
    unsigned unk_04;
    unsigned char enabled;
    unsigned char unk_09[3];
    void* packedParameters;
    void* levels;
    void* source;
    void* compatibleSource;
    unsigned short voiceToken;
    unsigned char unk_1E[6];
    unsigned kind;
    unsigned unk_28;
    float gain;
    WindWeatherRecord* record;
    unsigned voiceId;

    WindWeatherSound* Construct();
    static WindWeatherSound* Create(unsigned allocationEnd);
    void Destroy();
    WindWeatherSound* Delete(const volatile unsigned& flagsCell);
    void* Start();
    void Stop();
    void Play();
    void Update();
    void Publish();
    static unsigned TypeInfo();
    static unsigned TypeName();

private:
    static void ReleaseRecord(WindWeatherRecord* record);
    static long double Speed(void* state);
};

static_assert(sizeof(WindWeatherRecord) == 0x14);
static_assert(offsetof(WindWeatherRecord, volume) == 4);
static_assert(offsetof(WindWeatherRecord, rate) == 0xc);
static_assert(offsetof(WindWeatherRecord, word10) == 0x10);
static_assert(sizeof(WindWeatherSound) == 0x38);
#define WIND_WEATHER_OFFSET(member, offset) \
    static_assert(offsetof(WindWeatherSound, member) == offset)
WIND_WEATHER_OFFSET(table, 0);
WIND_WEATHER_OFFSET(unk_04, 4);
WIND_WEATHER_OFFSET(enabled, 8);
WIND_WEATHER_OFFSET(packedParameters, 0xc);
WIND_WEATHER_OFFSET(levels, 0x10);
WIND_WEATHER_OFFSET(source, 0x14);
WIND_WEATHER_OFFSET(compatibleSource, 0x18);
WIND_WEATHER_OFFSET(voiceToken, 0x1c);
WIND_WEATHER_OFFSET(kind, 0x24);
WIND_WEATHER_OFFSET(unk_28, 0x28);
WIND_WEATHER_OFFSET(gain, 0x2c);
WIND_WEATHER_OFFSET(record, 0x30);
WIND_WEATHER_OFFSET(voiceId, 0x34);
#undef WIND_WEATHER_OFFSET
}  // namespace nfs::audio

#endif
