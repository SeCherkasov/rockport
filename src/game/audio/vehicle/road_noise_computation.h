#pragma once
#include "game/audio/curves/range_curve.h"
#include "game/math/geometry/legacy_geometry.h"
namespace nfs::audio {
struct __attribute__((may_alias)) RoadNoiseVoice { void* handle; int parameters[11]; };
struct __attribute__((may_alias)) RoadNoiseLevels { int middleLevel, endLevel, middleRate, endRate; };
struct RoadNoiseWheelValues {
    const float* middle;
    const float* end;
    const float* magnitudes;
    const unsigned char* endActive;
    const unsigned char* middleActive;
};
struct RoadNoiseSkids { unsigned char state[4][2]; };
struct RoadNoiseTerrain { virtual unsigned Key() = 0; virtual const unsigned* Word(unsigned key) = 0; virtual ~RoadNoiseTerrain() = default; };
class RoadNoiseServices {
public:
    virtual const float* Velocity() = 0;
    virtual RoadNoiseWheelValues Wheels() = 0;
    virtual RoadNoiseSkids Skids() = 0;
    // Attribute owners may replace the output cell during the update.
    virtual int* Output() = 0;
    virtual const unsigned* Parameters() = 0;
    virtual bool PanEnabled() = 0;
    virtual int TextureShare() = 0;
    virtual float LoopStep() = 0;
    virtual RoadNoiseTerrain& Surface(unsigned slot) = 0;
    virtual RoadNoiseTerrain* BindTerrain(int wheel, bool previous) = 0;
    virtual void ReleaseTerrain(RoadNoiseTerrain*) = 0;
    virtual void Announce() = 0;
    virtual RoadNoiseVoice* AllocateVoice() = 0;
    virtual void BuildVoice(RoadNoiseVoice&, bool transition) = 0;
    virtual void FreeVoice(RoadNoiseVoice*) = 0;
    virtual void ReleaseVoice(RoadNoiseVoice*) = 0;
    virtual int Claims(RoadNoiseVoice&) = 0;
    virtual bool Paused() = 0;
    virtual void Publish(RoadNoiseVoice&) = 0;
    virtual void* CreateLoop(unsigned key) = 0;
    virtual void ReleaseLoop(void*) = 0;
    virtual void UpdateLoop(void*, const int (&parameters)[6], float step) = 0;
    virtual bool StitchActive(void*) = 0;
    virtual void DeleteStitch(void*) = 0;
    virtual void UpdateStitch(void*, const int (&parameters)[6]) = 0;
    virtual ~RoadNoiseServices() = default;
};
struct RoadNoiseRuntime {
    RoadNoiseServices* services;
    const math::KeyedFloatTableView* speedGraph;
    RangeCurve* gainCurve;
    RangeCurve* pitchCurve;
    RoadNoiseLevels* levels;
    RoadNoiseVoice* volatile* textureVoices;
    RoadNoiseVoice* volatile* surfaceVoices;
    void* volatile* surfaceLoops;
    RoadNoiseVoice* volatile* transitionVoices;
    void* volatile* transitionStitches;
    int* transitionLevels;
    unsigned* surfaceKinds;
};
void GenerateRoadNoiseParameters(RoadNoiseRuntime&);
void PlayRoadNoiseSurface(RoadNoiseRuntime&, int mode, int side);
void PlayRoadNoiseTransition(RoadNoiseRuntime&, int mode, int side);
void UpdateRoadNoise(RoadNoiseRuntime&);
int RoadNoiseLevelIndex(unsigned mode);
#if defined(__i386__)
struct RoadNoiseSound;
// A real bridge to the existing live vehicle, attribute and sound-library owners.
void RunRoadNoiseLegacy(RoadNoiseSound&, unsigned operation, int mode = 0, int side = 0);
#endif
} // namespace nfs::audio
