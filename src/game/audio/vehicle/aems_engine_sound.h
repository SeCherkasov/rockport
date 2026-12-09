#pragma once
#if defined(__x86_64__)
#include "game/audio/vehicle/aems_engine_computation.h"
namespace nfs::audio {
struct AemsEngineSound : AemsEngineRuntime { unsigned PublishParameters(); };
}
#else
#include "core/original.h"
#include <cstddef>

namespace nfs::audio {
// CARSFX_AEMSEngine: constructor 4F5C60 / factory 4F7E30 allocates 0x44 bytes.
struct AemsEngineSound {
    unsigned vtable;
    unsigned unk_04;
    unsigned char unk_08;
    unsigned char unk_09[3];
    int* output;
    void* readings;
    void* source;
    void* owner;
    unsigned short nodeReading;
    unsigned char unk_1e[6];
    unsigned unk_24;
    void* reverbNode;
    int wantedMode;
    void* sourceNode;
    void* record7;
    void* parameterSource;
    float pitchScale;
    int pitchOffset;

    AemsEngineSound* Construct();
    void Destroy();
    AemsEngineSound* Delete(const volatile unsigned& flags);
    static AemsEngineSound* Create(unsigned fromBottom);
    static unsigned TranslateKind(unsigned index);
    unsigned BindRecord(void* record);
    unsigned PostAttributeEvent();
    unsigned AcquireNode();
    unsigned PublishParameters();
private:
    void* CaptureBlend(volatile float& blend);
    int ShapePitch(int base, int cents);
};
static_assert(sizeof(AemsEngineSound) == 0x44);
static_assert(offsetof(AemsEngineSound, output) == 0x0c);
static_assert(offsetof(AemsEngineSound, owner) == 0x18);
static_assert(offsetof(AemsEngineSound, reverbNode) == 0x28);
static_assert(offsetof(AemsEngineSound, pitchScale) == 0x3c);
static_assert(offsetof(AemsEngineSound, pitchOffset) == 0x40);
}
#endif
