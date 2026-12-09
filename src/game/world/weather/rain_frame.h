#pragma once

#include "game/world/weather/rain_drop_state.h"
#include "game/math/calculation.h"
#include <array>
#include <cstdint>
#include <span>

namespace nfs::world {
struct TrackBoundaryView;
struct RainFrameDrop {
    unsigned char state, group, lane, unused;
};
struct RainFramePoint {
    float value[4];
};
struct RainCoverZone {
    float height;
    const TrackBoundaryView* boundary;
    short kind;
    float bounds[4];
};
struct RainFocusTarget {
    const float* basis;
    const float* position;
};
class RainFrameFocus {
  public:
    virtual const RainFocusTarget* Target() = 0;
    virtual int Kind() const = 0;
    virtual unsigned short Flag() = 0;
    virtual ~RainFrameFocus() = default;
};
struct RainFrameState {
    // 234/238/23c/240/244: the roof query flags and its borrowed result.
    int sheltered, shelterCopy, solidRoof, otherRoof;
    const RainCoverZone* roof;
    float roofProbe[3], wind[4];
    // Two views of the owner's point storage. Drop i uses element i*2;
    // the original owner interleaves the views at point indices zero/one.
    std::array<std::span<RainFramePoint>, 2> points;
    unsigned front, rear;
    std::span<RainFrameDrop> drops;
    unsigned counts[2], quotas[2];
    RainDriftState drift;
    // 33f4,3420,3440,3460; each scatter width group has a four-word stride.
    float weights[4], direction[3], scatterWidths[8], scatterBases[2];
    float driftVelocity[3], driftTarget[3], wait, delay;
    float minX, maxX, minY, maxY;
    float basis[16], inverse[16], windDirection[4], windLength;
    float gusts[20][4];
    unsigned falling;
};
struct RainFrameParameters {
    float width, depth, height, centerX, centerY, heightBias;
    float ahead, windScale, driftFactor, scatterWeight;
    float emitterDirection[3], scatterWidths[8], scatterBases[2];
};
class RainFrameServices {
  public:
    virtual const RainCoverZone* FindZone(const float* point, int kind) = 0;
    // These are the retained attribute/owner lookups. The numerical chase,
    // transform and random draws execute in UpdateRainFrame itself.
    virtual bool WindDegrees(const float* eye, float& degrees) = 0;
    virtual ~RainFrameServices() = default;
};
struct RainFrameRuntime {
    const volatile int& gameMode;
    const volatile int& paused;
    const volatile float& seconds;
    const float* cameraMatrix;
    const float* eye;
    const float* up;
    const volatile unsigned& view;
    RainFrameFocus& focus;
    RainFrameServices& services;
    const RainFrameParameters& parameters;
    const volatile int& resetScatter;
    const volatile float& shelterFraction;
    int& publishedShelter;
    std::uint16_t (&previousHeadings)[2];
    int& driftPhase;
    float& driftClock;
    float& previousScatterBase;
    unsigned& randomSeed;
};
void UpdateRainFrame(RainFrameState&, RainFrameRuntime&);
void UpdateRainDrift(RainFrameState&, RainFrameRuntime&);
void ResetRainScatter(RainFrameState&, RainFrameRuntime&);
} // namespace nfs::world
