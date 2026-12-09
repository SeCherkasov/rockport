#pragma once
namespace nfs::lua {
struct CareerRaceSource {
    void* context;
    const void* (*findRace)(void*, void* activity);
    float (*timeOfDay)(void*, const void* race);
    // Borrowed runtime state, supplied by the sky/rain owner.
    volatile unsigned* rainIntensityOverride;
    volatile float* skyTimeOfDay;
};
unsigned SetCareerRainChance(float, const CareerRaceSource&);
bool ApplyCareerTimeOfDay(void* activity, const CareerRaceSource&);
}
