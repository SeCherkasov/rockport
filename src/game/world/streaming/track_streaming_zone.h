#pragma once
#include "game/world/streaming/track_streaming_math.h"

namespace nfs::world {
// Borrowed fixed-format candidates keep height +14 and four zone IDs +30.
// Providers expose live native references rather than packed pointer words.
struct StreamingZoneSource {
    void* context;
    const void* (*nextCandidate)(void*, const float*, const void* previous);
    bool (*findLabel)(void*, const float*, short* identifier);
    float (*motionSpeedLimit)(void*);
    int (*barrierCount)(void*);
    const float* (*barriers)(void*); // XY pairs, two endpoints per 16-byte row.
};
// Complete decision of 72DB80, including fallback and barrier rejection.
short PredictStreamingZone(const StreamingZoneSource&, TrackStreamingMotion&);
} // namespace nfs::world
