#pragma once
#if defined(__x86_64__)
#include "game/audio/vehicle/road_noise_computation.h"
namespace nfs::audio {
struct RoadNoiseSound : RoadNoiseRuntime {
    void GenerateParameters() { GenerateRoadNoiseParameters(*this); }
    void PlaySurface(int mode,int side) { PlayRoadNoiseSurface(*this,mode,side); }
    void PlayTransition(int mode,int side) { PlayRoadNoiseTransition(*this,mode,side); }
    void Update() { UpdateRoadNoise(*this); }
    static int LevelIndex(unsigned mode) { return RoadNoiseLevelIndex(mode); }
};
}
#else
#include <cstddef>
#include "game/audio/controllers/sound_controller.h"

namespace nfs::audio {
struct WheelSoundController;
struct VehicleSoundState;

// Owns the two interleaved road-sound channels in the 0x80-byte allocation.
struct __attribute__((may_alias)) RoadNoiseSound {
    SoundController base;
    unsigned unk_20;
    unsigned unk_24;
    WheelSoundController* wheels;
    void* firstEmitter;
    void* secondEmitter;
    unsigned unk_34;
    void* textureVoices[2];
    void* surfaceVoices[2];
    void* surfaceLoops[2];
    void* transitionVoices[2];
    void* transitionStitches[2];
    int transitionLevels[2];
    unsigned surfaceKinds[2];
    int middleLevel;
    int endLevel;
    int middleRate;
    int endRate;

    RoadNoiseSound* Initialize();
    void AttachController(void* controller);
    void InitializeEffects();
    void GenerateParameters();
    void PlaySurface(int mode, int side);
    void PlayTransition(int mode, int side);
    void Update();
    void ReleaseChannels();
    void Destroy();
    RoadNoiseSound* Delete(unsigned flags);
    static int LevelIndex(unsigned mode);
};
static_assert(sizeof(RoadNoiseSound) == 0x80);
static_assert(offsetof(RoadNoiseSound, wheels) == 0x28);
static_assert(offsetof(RoadNoiseSound, firstEmitter) == 0x2c);
static_assert(offsetof(RoadNoiseSound, textureVoices) == 0x38);
static_assert(offsetof(RoadNoiseSound, surfaceVoices) == 0x40);
static_assert(offsetof(RoadNoiseSound, surfaceLoops) == 0x48);
static_assert(offsetof(RoadNoiseSound, transitionVoices) == 0x50);
static_assert(offsetof(RoadNoiseSound, transitionStitches) == 0x58);
static_assert(offsetof(RoadNoiseSound, transitionLevels) == 0x60);
static_assert(offsetof(RoadNoiseSound, surfaceKinds) == 0x68);
static_assert(offsetof(RoadNoiseSound, middleLevel) == 0x70);
static_assert(offsetof(RoadNoiseSound, endRate) == 0x7c);
}  // namespace nfs::audio

#endif
