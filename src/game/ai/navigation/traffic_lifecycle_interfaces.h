#pragma once

#include "game/ai/navigation/aiactiontraffic.h"
#include <cstddef>

namespace nfs::ai::traffic {
// Native 4069B6..406A46: heading immediately precedes the temporary navigator.
struct __attribute__((may_alias)) RoadProbe {
    unsigned char unknown00[0x50];
    volatile unsigned char valid;
    unsigned char unknown51[0x27];
    volatile unsigned mode;
    unsigned unknown7c;
    volatile unsigned laneMode;
    unsigned char unknown84[0x264];
};
struct RoadEligibility {
    float heading[3];
    RoadProbe road;
    volatile int credit;
    AIActionTraffic* action;
    unsigned reply;
};
struct TrafficDestruction {
    AIActionTraffic* action;
    volatile int credit;
    void* reply;
};
static_assert(sizeof(RoadProbe) == 0x2e8);
static_assert(offsetof(RoadProbe, valid) == 0x50);
static_assert(offsetof(RoadProbe, mode) == 0x78);
static_assert(offsetof(RoadProbe, laneMode) == 0x80);
static_assert(offsetof(RoadEligibility, road) == 0xc);
static_assert(offsetof(RoadEligibility, credit) == 0x2f4);
static_assert(offsetof(RoadEligibility, action) == 0x2f8);
}  // namespace nfs::ai::traffic
