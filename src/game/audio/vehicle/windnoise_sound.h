#pragma once
#if defined(__x86_64__)
#include "game/audio/vehicle/wind_sound_computation.h"
namespace nfs::audio {
struct WindNoiseSound : WindSoundRuntime { void Update(); void* Publish(); };
}
#else
#pragma once
#include <cstddef>

namespace nfs::audio {
using WindNoiseWord = unsigned;

// CARSFX_WindNoise, table 899424; factory 4F7BF0 allocates 120 bytes.
struct WindNoiseSound {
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
    unsigned char requested;
    unsigned char flag29;
    unsigned char unk_2A[0x66];
    float firstPosition[3];
    unsigned char unk_9C[4];
    float secondPosition[3];
    unsigned char unk_AC[0x40];
    float elapsed;
    unsigned stamp;
    unsigned char unk_F4[8];
    float blend;
    int master;
    void* driver;
    int firstDirection;
    int distance;
    int secondDirection;
    unsigned unk_114;
    void* firstPlayer;
    void* secondPlayer;

    WindNoiseSound* Construct();
    void Destroy();
    static WindNoiseSound* Create(unsigned end);
    WindNoiseSound* Delete(const volatile WindNoiseWord& flagsCell);
    static unsigned TypeInfo();
    static unsigned TypeName();
    static int PlayerKind(unsigned code);
    static unsigned Zero();
    void BindPlayer(void* player);
    void AttachSource(void* incoming);
    void Start();
    void Stop();
    void Update();  // Native incoming word is never read.
    void* Publish();
};
static_assert(sizeof(WindNoiseSound) == 0x120);
#define WINDNOISE_OFFSET(member, offset) static_assert(offsetof(WindNoiseSound, member) == offset)
WINDNOISE_OFFSET(table, 0);
WINDNOISE_OFFSET(enabled, 8);
WINDNOISE_OFFSET(levels, 0x10);
WINDNOISE_OFFSET(source, 0x14);
WINDNOISE_OFFSET(compatibleSource, 0x18);
WINDNOISE_OFFSET(voiceToken, 0x1c);
WINDNOISE_OFFSET(kind, 0x24);
WINDNOISE_OFFSET(requested, 0x28);
WINDNOISE_OFFSET(firstPosition, 0x90);
WINDNOISE_OFFSET(secondPosition, 0xa0);
WINDNOISE_OFFSET(elapsed, 0xec);
WINDNOISE_OFFSET(stamp, 0xf0);
WINDNOISE_OFFSET(blend, 0xfc);
WINDNOISE_OFFSET(master, 0x100);
WINDNOISE_OFFSET(driver, 0x104);
WINDNOISE_OFFSET(firstDirection, 0x108);
WINDNOISE_OFFSET(distance, 0x10c);
WINDNOISE_OFFSET(secondDirection, 0x110);
WINDNOISE_OFFSET(firstPlayer, 0x118);
WINDNOISE_OFFSET(secondPlayer, 0x11c);
#undef WINDNOISE_OFFSET
}  // namespace nfs::audio

#endif
