#pragma once

#include <cstddef>

namespace nfs::sim {

// The original publishes these words individually at 0x008F8308..0x008F8318.
struct WorldClockState {
    float seconds;
    int publishedTicks;
    int ticks;
    unsigned turns;
    unsigned consumed;
};
static_assert(sizeof(WorldClockState) == 0x14);
static_assert(offsetof(WorldClockState, publishedTicks) == 0x04);
static_assert(offsetof(WorldClockState, ticks) == 0x08);
static_assert(offsetof(WorldClockState, turns) == 0x0c);
static_assert(offsetof(WorldClockState, consumed) == 0x10);

struct WorldStep {
    int ticks;
    float seconds;
    float carry;
    unsigned char reserved[8];
};
static_assert(sizeof(WorldStep) == 0x14);
static_assert(offsetof(WorldStep, seconds) == 0x04);
static_assert(offsetof(WorldStep, carry) == 0x08);
static_assert(offsetof(WorldStep, reserved) == 0x0c);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern WorldClockState worldClockState __asm__("worldClockState");
extern WorldStep worldStep __asm__("worldStep");
#endif

}  // namespace nfs::sim
