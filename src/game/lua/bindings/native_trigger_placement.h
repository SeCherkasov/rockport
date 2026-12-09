#pragma once
#include "game/world/roads/wroadnav.h"
#include "game/race/racers/racer_info.h"
namespace nfs::lua {
struct TriggerPlacementSource {
    void* context;
    void (*startPosition)(void*, float*);
    void (*startHeading)(void*, float*);
    // Native construction owns spline/trail buffers and movementBindings.
    world::WRoadNav* (*constructProbe)(void*);
    void (*destroyProbe)(void*, world::WRoadNav*);
    race::RacerInfo* (*record)(void*, unsigned index);
    void* (*racerObject)(void*, unsigned key);
    void* (*placementInterface)(void*, void* object);
    const volatile unsigned* (*standingPoint)(void*, void* object, unsigned* scratch);
    void (*place)(void*, void* carrier, const float* position, const float* direction);
    bool (*onlinePending)(void*);
    void (*prepareStreaming)(void*, const float* position);
    bool (*loading)(void*);
    void (*fade)(void*);
    void (*loadingFrame)(void*);
    unsigned (*userMode)(void*);
    void* (*firstPlayerObject)(void*);
};
void PlaceScriptRacersOnLanes(const TriggerPlacementSource&);
void WarpScriptPlayer(const float* position, const float* direction,
                       const TriggerPlacementSource&);
}
