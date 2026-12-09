#pragma once
#include "game/ai/spawn/spawn_manager.h"
#include "game/ai/spawn/spawn_candidates.h"
#include "game/world/roads/road_profile_queries.h"
namespace nfs::world {
struct WRoadNav;
}
namespace nfs::sim {
struct SimulationRandom;
}
namespace nfs::ai::spawn {
struct AdmissionRuntime {
    void* context;
    const volatile float* minimumDistance;
    const volatile float* maximumDistance;
    unsigned (*basePosition)(void*, OutputArgument&);
    unsigned (*roadProbe)(void*, const float* roadPoint, unsigned mask, unsigned unused);
    Vehicle* const volatile* const volatile* vehicles;
    const volatile unsigned* vehicleCount;
};
// Only ownership is supplied by the owner. Placement and admission run here.
struct NavigatorOwner {
    void* context;
    world::WRoadNav* (*construct)(void*);
    void (*destroy)(void*, world::WRoadNav*);
};
struct CandidateRuntime {
    void* context;
    unsigned (*refresh)(void*, unsigned incomingReply);
    const volatile int* highWater;
    const int* slots;
    world::RoadProfileSource road;
    sim::SimulationRandom* random;
    volatile unsigned* laneCursor;
    NavigatorOwner navigator;
    const AdmissionRuntime* admission;
};
bool CheckPosition(const AdmissionRuntime&, AdmissionArguments&);
bool CheckPosition(const AdmissionRuntime&, const float*, unsigned measure, int first, int second,
                   bool bounded);
unsigned PickSegmentPoint(const CandidateRuntime&, SegmentArguments&);
bool GetSpawnLocation(const CandidateRuntime&, LocationArguments&, unsigned incomingReply = 0);
bool GetSpawnLocation(const CandidateRuntime&, short*, signed char*, unsigned*);
} // namespace nfs::ai::spawn
