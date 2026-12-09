#pragma once
#include "game/world/roads/wroadnav.h"

namespace nfs::ai {
namespace race_avoidance {struct Input;}
// Native storage owns the ring; these operations retain the original 64-byte
// cookie format and the navigator's independent oldest-cookie cursor.
void UpdateNativeRaceTrail(world::WRoadNav&, unsigned thresholdWord);
bool NativeRaceTrailContains(const world::WRoadNav&,unsigned segment,bool includePassed);
float NativeRaceTrailCurvature(world::WRoadNav&, const float* point, const float* heading);
// UpdateOccluded776600, including optional typed 775BE0 avoidables.
void UpdateNativeRaceRoadVisibility(world::WRoadNav&,const float* point,
                                   const race_avoidance::Input* avoidables=nullptr);
bool RecoverNativeRaceRoadPath(world::WRoadNav&,const float* point,
                              const float* heading,float lookAhead);
float AdvanceNativeRaceLookAhead(world::WRoadNav&, const float* point,
                                const float* heading, float reach);
}
