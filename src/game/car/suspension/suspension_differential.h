#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::car::drive_torque {
union __attribute__((may_alias)) DifferentialArgument {
    volatile unsigned char locked;
    volatile float remainder;
    volatile unsigned bits;
};
struct DifferentialDemand;

// The two rates, contact words and resulting shares used by the suspension's
// centre/axle differential. This record has no independent owned resources.
struct __attribute__((may_alias)) Differential {
    volatile float angular[2];
    volatile int traction[2];
    volatile float bias;
    volatile float factor;
    volatile float split[2];

    void Calculate(DifferentialArgument& argument);
    static void NFS_THISCALL CalculateEntry(void*, unsigned char);
private:
    void PublishFixed();
    DifferentialDemand MeasureDemand(DifferentialArgument&) const;
    void PublishDemand(const DifferentialDemand&, DifferentialArgument&);
    void ClampShares();
};
static_assert(sizeof(DifferentialArgument) == 4);
static_assert(offsetof(Differential, angular) == 0);
static_assert(offsetof(Differential, traction) == 8);
static_assert(offsetof(Differential, bias) == 0x10);
static_assert(offsetof(Differential, factor) == 0x14);
static_assert(offsetof(Differential, split) == 0x18);
static_assert(sizeof(Differential) == 0x20);
}  // namespace nfs::car::drive_torque
