#pragma once

#include "core/original.h"
#include "game/math/calculation.h"
#include "game/car/powertrain/engine_drivetrain.h"
#include <cstddef>

namespace nfs::car {
struct EngineSpline;
struct SplineSimulationTable {
    void* unk_00[11];
    unsigned char NFS_THISCALL (*engaged)(EngineSpline*);
};
struct SplineGearControl;
struct SplineGearControlTable {
    void* unk_00;
    int NFS_THISCALL (*current)(SplineGearControl*);
    void* unk_08;
    void NFS_THISCALL (*shift)(SplineGearControl*, int);
};
// Slot4 is the current gear. AutomaticTransmission's slot8 is a different
// accepted operation; keep the observed prefixes distinct at the same +4C.
struct __attribute__((may_alias)) SplineGearControl {
    SplineGearControlTable* volatile table;
    int Current() { return table->current(this); }
    void Shift(int gear) { table->shift(this, gear); }
};
struct SplineThrottleSink;
struct SplineThrottleSinkTable {
    void* unk_00[6];
    void NFS_THISCALL (*feed)(SplineThrottleSink*, unsigned value);
};
struct __attribute__((may_alias)) SplineThrottleSink {
    SplineThrottleSinkTable* volatile table;
};
// Physical receiver and table are captured at distinct native points.
struct SplineSimulationTail {
    SplineThrottleSink* sink;
    SplineThrottleSinkTable* table;
};
#if defined(__i386__)
static_assert(offsetof(SplineSimulationTail, table) == 4);
#endif
#if defined(__i386__)
static_assert(sizeof(SplineSimulationTail) == 8);
#endif
struct __attribute__((may_alias)) SplineRpmLimits {
    unsigned char unk_00[0x54];
    volatile float limitAt54;
    volatile float redline;
    volatile float idle;
};
struct __attribute__((may_alias)) SplineDifferentialState {
    union {
        unsigned char unk_00[0x80];
        TransmissionRatioTables ratioTables;
        struct { unsigned char unk_00_load[0x70]; volatile float frontLoad; };
    };
    volatile float driveScale;
};
#if defined(__i386__)
static_assert(offsetof(SplineSimulationTable, engaged) == 0x2c);
#endif
#if defined(__i386__)
static_assert(offsetof(SplineGearControlTable, current) == 4);
#endif
#if defined(__i386__)
static_assert(offsetof(SplineGearControlTable, shift) == 0xc);
#endif
#if defined(__i386__)
static_assert(offsetof(SplineThrottleSinkTable, feed) == 0x18);
#endif
static_assert(offsetof(SplineRpmLimits, limitAt54) == 0x54);
static_assert(offsetof(SplineRpmLimits, redline) == 0x58);
static_assert(offsetof(SplineRpmLimits, idle) == 0x5c);
static_assert(offsetof(SplineDifferentialState, driveScale) == 0x80);
static_assert(offsetof(SplineDifferentialState, ratioTables) == 0);
#if defined(__i386__)
static_assert(sizeof(SplineGearControl) == 4);
#endif
}  // namespace nfs::car
