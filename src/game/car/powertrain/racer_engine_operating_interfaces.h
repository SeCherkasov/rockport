#pragma once

#include "core/original.h"
#include "game/math/calculation.h"
#include <cstddef>

namespace nfs::car {
struct EngineRacer;
// Borrowed table prefixes for the existing +54 torque/NOS and +78 wobble
// interfaces. They do not describe new allocations or ownership.
struct RacerChargePort;
struct RacerChargeTable {
    void* unk_00[11];
    unsigned char NFS_THISCALL (*canCharge)(RacerChargePort*);
};
struct __attribute__((may_alias)) RacerChargePort {
    RacerChargeTable* volatile table;
    unsigned char CanCharge() { return table->canCharge(this); }
};
struct RacerWobblePort;
struct RacerWobbleTable {
    void* unk_00;
    unsigned char NFS_THISCALL (*blocked)(RacerWobblePort*);
};
struct __attribute__((may_alias)) RacerWobblePort {
    RacerWobbleTable* volatile table;
    unsigned char Blocked() { return table->blocked(this); }
};
struct RacerTorqueTable {
    void* unk_00[20];
    math::Calculation NFS_THISCALL (*torque)(EngineRacer*, unsigned rpmBits);
};
struct RacerTorqueModeSource;
struct RacerTorqueModeTable {
    void* unk_00[22];
    int NFS_THISCALL (*mode)(RacerTorqueModeSource*);
};
struct __attribute__((may_alias)) RacerTorqueModeSource {
    RacerTorqueModeTable* volatile table;
};
// The control provider's existing record includes the throttle at +14. Its
// nitrous byte at +21 is already described by RacerControlRecord.
struct __attribute__((may_alias)) RacerThrottleRecord {
    unsigned char unk_00[0x14];
    volatile float throttle;
};
#if defined(__i386__)
static_assert(offsetof(RacerChargeTable, canCharge) == 0x2c);
#endif
#if defined(__i386__)
static_assert(offsetof(RacerWobbleTable, blocked) == 4);
#endif
#if defined(__i386__)
static_assert(offsetof(RacerTorqueTable, torque) == 0x50);
#endif
#if defined(__i386__)
static_assert(offsetof(RacerTorqueModeTable, mode) == 0x58);
#endif
static_assert(offsetof(RacerThrottleRecord, throttle) == 0x14);
}  // namespace nfs::car
