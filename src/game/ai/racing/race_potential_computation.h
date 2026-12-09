#pragma once
#include "game/ai/racing/vehicle_potential_services.h"
namespace nfs::ai {
struct RacePotentialQueries {
    void* context;
    bool (*rampsEnabled)(void* context);
    void** (*players)(void* context);
    unsigned (*count)(void* context);
};
struct RacePotentialRuntime {
    void* volatile& vehicle;
    void* volatile& racer;
    volatile unsigned char& engaged;
    volatile unsigned char& fleeing;
    volatile float& speedCatchup;
    volatile float& gripCatchup;
    volatile float& accelerationCatchup;
    volatile float& nosRange;
    volatile float& nosRatio;
    volatile float& nosCapacity;
    volatile float& minimumGrip;
    volatile float& maximumGrip;
    volatile float& maximumSpeed;
    const RacePotentialQueries& queries;
    const VehiclePotentialServices& services;
};
// Original 0x00428450, including all own/roster queries and nine publications.
void ComputeRacePotentials(RacePotentialRuntime& runtime);
} // namespace nfs::ai
