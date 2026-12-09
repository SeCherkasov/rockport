#pragma once
namespace nfs::world {
struct RainDropRecord { float x, y, elapsed, duration, size, velocity; unsigned tag; };
static_assert(sizeof(RainDropRecord) == 28);
struct RainDropList { int count; RainDropRecord drops[20]; };
void SeedRainDropList(RainDropList&, unsigned& seed);
struct RainDriftState {
    float fraction;
    int baseAngle;
    int angles[2];
    float factors[2];
};
void SetRainFraction(RainDriftState&, float fraction);
void StoreRainDrift(RainDriftState&, unsigned slot, float factor);
}
