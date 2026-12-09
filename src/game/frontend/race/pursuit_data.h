#pragma once

#include <cstddef>
#include <cstdint>
#include "core/original.h"

namespace nfs::frontend {

struct PursuitData {
    uint8_t inPursuit;
    uint8_t unk_01[3];
    float duration;
    int damagedPoliceVehicles;
    int immobilizedPoliceVehicles;
    int spikeStripsDodged;
    int roadblocksDodged;
    int costToState;
    int field_1c;
    int field_20;
    unsigned pendingSafeHouseNotice;
    int milestoneCount;
    void* milestones[32];
};
static_assert(sizeof(PursuitData) == 0xac);
static_assert(offsetof(PursuitData, duration) == 0x04);
static_assert(offsetof(PursuitData, damagedPoliceVehicles) == 0x08);
static_assert(offsetof(PursuitData, immobilizedPoliceVehicles) == 0x0c);
static_assert(offsetof(PursuitData, spikeStripsDodged) == 0x10);
static_assert(offsetof(PursuitData, roadblocksDodged) == 0x14);
static_assert(offsetof(PursuitData, costToState) == 0x18);
static_assert(offsetof(PursuitData, field_1c) == 0x1c);
static_assert(offsetof(PursuitData, field_20) == 0x20);
static_assert(offsetof(PursuitData, pendingSafeHouseNotice) == 0x24);
static_assert(offsetof(PursuitData, milestoneCount) == 0x28);
static_assert(offsetof(PursuitData, milestones) == 0x2c);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern PursuitData pursuitData __asm__("pursuitData");
#endif

[[gnu::always_inline]] inline PursuitData& CurrentPursuitData() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return pursuitData;
#else
    return *reinterpret_cast<PursuitData*>(0x0091d3d8u);
#endif
}

}  // namespace nfs::frontend
