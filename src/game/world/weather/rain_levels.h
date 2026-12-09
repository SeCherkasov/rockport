#pragma once
#include "game/world/weather/rain_render.h"
#include "game/world/weather/weather_field.h"
namespace nfs::world {
struct RainLevelState {
    RainDropList marks;
    unsigned counters[3];
    float secondary,intensity,height,target,eased;
    float scatterReady;
    unsigned scatterPhase;
};
struct RainLevelTuning {
    float angularSpeed,screenScale,ease,primaryTime,secondaryTime,forcedFraction;
    float markSpeed,markAdvance,markThreshold;
};
class RainLevelServices {
public:
    virtual bool Ready()=0;
    virtual unsigned QueryShelter()=0;
    virtual void SubmitScreenLevels(const float* values)=0;
    virtual ~RainLevelServices()=default;
};
struct RainLevelRuntime {
    RainFrameRuntime& frame;
    RainRenderEnvironment& render;
    WeatherField& field;
    RainLevelServices& services;
    const volatile int& cameraMode;
    const volatile unsigned& forced;
    const volatile unsigned& fieldReady;
    const volatile unsigned& terrainReady;
    const volatile unsigned& freezeMarks;
    const volatile int& disableMarks;
    const float* motion;
    const RainFrameState* const volatile& visibleHolder;
    RainScatterState* const volatile& facingSink;
    float& angle;
    const volatile float& secondaryFloor;
    const RainLevelTuning& tuning;
    // Unwritten words of the original screen-effect scratch block are supplied
    // by its owner; only words 0..4 and 19 are replaced by this producer.
    float (&screenScratch)[20];
};
void StepRainWanderingMarks(RainLevelState&,RainFrameState&,RainLevelRuntime&);
struct RainMarkRuntime {
    float seconds;
    const float* motion;
    int cameraMode;
    bool freeze,disabled;
    unsigned& randomSeed;
    float speedScale,advance,threshold;
};
void AdvanceRainMarks(RainDropList&,float rainFraction,const RainMarkRuntime&);
void StepRainLevels(RainLevelState&,RainFrameState&,RainScatterState&,RainLevelRuntime&);
}
