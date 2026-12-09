#pragma once
#if defined(__x86_64__)
#include "game/audio/controllers/engine_sound_computation.h"
namespace nfs::audio {
struct EngineSoundController : EngineSoundRuntime {
    void UpdateRpm(const volatile unsigned&);
    void UpdateTorque();
    void UpdateVolume();
    bool IsQuiet();
    void StartCountdown();
    void PublishMixerOutput();
    void PublishPosition();
    void RunMixerStages(unsigned elapsedWord);
    void UpdateOscillators(const volatile unsigned&);
    void UpdateCompression(const volatile unsigned&);
    void UpdateFilter();
    void UpdateRedline(const volatile unsigned&);
    void ReportMoment(unsigned residualEvent);
    // 4bc420 has an unwritten caller-frame word, observable only if moment kind
    // changes between its two reads. Native callers provide that word explicitly.
    void Update(const volatile unsigned&, unsigned residualMomentEvent);
};
}
#else
#include "game/audio/controllers/sound_controller.h"
#include "game/math/sampling/average.h"
#include <cstddef>

namespace nfs::audio {
struct EngineEnvelope {
    unsigned unk_00;
    float unk_04;
    unsigned unk_08, unk_0c, unk_10;
    float value;
    unsigned char active, unk_19[3];
};
struct EngineCompressionBank {
    unsigned unk_00, unk_04[6], unk_1c[6], unk_34[6];
    unsigned char unk_4c[6], unk_52[2];
    unsigned unk_54[6], unk_6c, unk_70;
    float value;
    unsigned char active, unk_79[3];
};
struct __attribute__((may_alias)) EngineSoundController {
    SoundController base;
    unsigned unk_20, listenerKind;
    void* settings;
    void* stateSource;
    void* unk_30;
    void* sound;
    unsigned unk_38[2];
    float position[3];
    unsigned unk_4c;
    math::Average torqueSamples, unk_78, rpmSamples;
    float countdown;
    unsigned char rollingStart, unk_cd[3];
    int volume;
    unsigned char redlining, previousRedlining, unk_d6[2];
    EngineEnvelope torqueEnvelope, rpmEnvelope;
    unsigned char risingRpm, unk_111[3];
    float rpmSlew, rpm;
    unsigned previousRpm;
    float smoothedRpm, torque, smoothedTorque;
    unsigned unk_12c;
    unsigned char reported, unk_131[3];
    int filter;
    unsigned char quiet, unk_139[3];
    float filterLfo, rpmLfo, torqueLfo;
    unsigned short rpmPhase, torquePhase, filterPhase;
    unsigned char compressionPending, unk_14f;
    EngineCompressionBank compression;
    void* destroyedHandler;
    void* countdownHandler;
    unsigned char unk_1d4[12];

    EngineSoundController* Construct();
    void Destroy();
    EngineSoundController* Delete(const volatile unsigned& flags);
    void Attach(unsigned* source);
    void Configure();
    static int MapSource(unsigned kind);
    void KeepSource(void* record);
    bool IsQuiet();
    void Update(const volatile unsigned& elapsedWord);
    void PublishPosition();
    void RunMixerStages(unsigned elapsedWord);
    void PublishMixerOutput();
    void ReportMoment(unsigned residualEvent);
    void VehicleDestroyed(void* message);
    void StartCountdown();
    void UpdateRpm(const volatile unsigned& elapsedWord);
    void UpdateTorque();
    void UpdateVolume();
    void UpdateRedline(const volatile unsigned& elapsedWord);
    void UpdateOscillators(const volatile unsigned& elapsedWord);
    void UpdateFilter();
    void UpdateCompression(const volatile unsigned& elapsedWord);
    static const void* NFS_THISCALL FactoryTag(const EngineSoundController*);
    static const char* NFS_THISCALL FactoryClassName(const EngineSoundController*);
    template <std::size_t FieldOffset>
    static long double NFS_THISCALL ReadTelemetry(const EngineSoundController*);
    void InitializeEnvelopes();
    void InitializeCompression();
    void RegisterHandlersAndReset();
};
static_assert(sizeof(EngineEnvelope) == 0x1c);
static_assert(sizeof(EngineCompressionBank) == 0x7c);
static_assert(sizeof(EngineSoundController) == 0x1e0);
static_assert(offsetof(EngineSoundController, torqueSamples) == 0x50);
static_assert(offsetof(EngineSoundController, unk_78) == 0x78);
static_assert(offsetof(EngineSoundController, rpmSamples) == 0xa0);
static_assert(offsetof(EngineSoundController, torqueEnvelope) == 0xd8);
static_assert(offsetof(EngineSoundController, rpmEnvelope) == 0xf4);
static_assert(offsetof(EngineSoundController, compression) == 0x150);
static_assert(offsetof(EngineSoundController, destroyedHandler) == 0x1cc);
static_assert(offsetof(EngineSoundController, countdownHandler) == 0x1d0);
}  // namespace nfs::audio

#endif
