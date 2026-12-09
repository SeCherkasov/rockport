#pragma once

#include "core/original.h"
#include "game/math/calculation.h"
#include "game/car/powertrain/engine_drivetrain.h"
#include <cstddef>
#include <cstdint>

namespace nfs::car {
struct EngineRacer;
// Borrowed callback prefixes used by simulation and shift timers. These
// describe neither complete provider allocations nor their ownership.
struct RacerSimulationTable {
    void* unk_00[11];
    unsigned char NFS_THISCALL (*isShifting)(EngineRacer*);
    void* unk_30;
    unsigned char NFS_THISCALL (*hasLimiter)(EngineRacer*);
    void NFS_THISCALL (*updateEcu)(EngineRacer*);
    math::Calculation NFS_THISCALL (*readThrottle)(EngineRacer*);
    void NFS_THISCALL (*updateInduction)(EngineRacer*, std::uintptr_t, unsigned);
    math::Calculation NFS_THISCALL (*updateNitrous)(EngineRacer*, std::uintptr_t, unsigned, unsigned);
    void NFS_THISCALL (*advanceShift)(EngineRacer*, unsigned);
    int NFS_THISCALL (*requestGear)(EngineRacer*, int, float);
    math::Calculation NFS_THISCALL (*readTorque)(EngineRacer*, float);
};
struct RacerSimulationOwner;
struct RacerSimulationOwnerTable {
    void* unk_00[8];
    unsigned char NFS_THISCALL (*blocked)(RacerSimulationOwner*);
    void* unk_24;
    math::Calculation NFS_THISCALL (*lean)(RacerSimulationOwner*);
    void* unk_2c[27];
    math::Calculation NFS_THISCALL (*speed)(RacerSimulationOwner*);
    void* unk_9c[12];
    std::uintptr_t NFS_THISCALL (*mode)(RacerSimulationOwner*);
};
struct __attribute__((may_alias)) RacerSimulationOwner {
    RacerSimulationOwnerTable* volatile table;
    unsigned char Blocked() { return table->blocked(this); }
    math::Calculation Lean() { return table->lean(this); }
    std::uintptr_t Mode() { return table->mode(this); }
};
struct __attribute__((may_alias)) RacerControlRecord {
    union {
        unsigned char unk_00[0x21];
        struct __attribute__((packed)) {
            unsigned char unk_00_timer[0x14];
            volatile float shiftTimerScale;
            unsigned char unk_18_timer[9];
        };
    };
    volatile unsigned char nitrousLevel;
};
struct RacerControlSource;
struct RacerControlSourceTable {
    void* unk_00[2];
    RacerControlRecord* NFS_THISCALL (*record)(RacerControlSource*);
    void* unk_0c[13];
    unsigned char NFS_THISCALL (*canDecideShift)(RacerControlSource*);
};
struct __attribute__((may_alias)) RacerControlSource {
    RacerControlSourceTable* volatile table;
    RacerControlRecord* Record() { return table->record(this); }
    unsigned char CanDecideShift() { return table->canDecideShift(this); }
};
struct RacerWheelSet;
struct RacerWheelSetTable {
    void* unk_00[2];
    int NFS_THISCALL (*kind)(RacerWheelSet*);
    void* unk_0c[6];
    unsigned char NFS_THISCALL (*grounded)(RacerWheelSet*, int);
    void* unk_28[2];
    math::Calculation NFS_THISCALL (*load)(RacerWheelSet*, int);
    void* unk_34[6];
    int NFS_THISCALL (*count)(RacerWheelSet*);
    math::Calculation NFS_THISCALL (*angularVelocity)(RacerWheelSet*, int);
    void NFS_THISCALL (*setAngularVelocity)(RacerWheelSet*, int, float);
};
struct __attribute__((may_alias)) RacerWheelSet {
    RacerWheelSetTable* volatile table;
    int Kind() { return table->kind(this); }
    unsigned char Grounded(int wheel) { return table->grounded(this, wheel); }
    math::Calculation Load(int wheel) { return table->load(this, wheel); }
    int Count() { return table->count(this); }
};
struct RacerTorqueBoost;
struct RacerTorqueBoostTable {
    void* unk_00;
    math::Calculation NFS_THISCALL (*factor)(RacerTorqueBoost*);
};
struct __attribute__((may_alias)) RacerTorqueBoost {
    RacerTorqueBoostTable* volatile table;
    math::Calculation Factor() { return table->factor(this); }
};
struct RacerRpmWobble;
struct RacerRpmWobbleTable {
    void* unk_00[2];
    void NFS_THISCALL (*stop)(RacerRpmWobble*);
};
struct __attribute__((may_alias)) RacerRpmWobble {
    RacerRpmWobbleTable* volatile table;
    void Stop() { table->stop(this); }
};
// The +4C interface already has a maintained gearbox view. Only its additional
// coupling slot is specified by this borrowed prefix, without enlarging it.
struct RacerClutchCoupling;
struct RacerClutchCouplingTable {
    void* unk_00[4];
    unsigned char NFS_THISCALL (*coupled)(RacerClutchCoupling*);
};
struct __attribute__((may_alias)) RacerClutchCoupling {
    RacerClutchCouplingTable* volatile table;
    unsigned char Coupled() { return table->coupled(this); }
};
struct __attribute__((may_alias)) RacerTransmissionRecord {
    union {
        unsigned char unk_00[0x6c];
        TransmissionRatioTables ratioTables;
    };
    volatile float lift;
    volatile float frontLoad;
    volatile float lowGearDrag;
    unsigned char unk_78[8];
    volatile float finalDrive;
};
#if defined(__i386__)
static_assert(offsetof(RacerSimulationTable, isShifting) == 0x2c);
#endif
#if defined(__i386__)
static_assert(offsetof(RacerSimulationTable, hasLimiter) == 0x34);
#endif
#if defined(__i386__)
static_assert(offsetof(RacerSimulationTable, updateEcu) == 0x38);
#endif
#if defined(__i386__)
static_assert(offsetof(RacerSimulationTable, readThrottle) == 0x3c);
#endif
#if defined(__i386__)
static_assert(offsetof(RacerSimulationTable, updateInduction) == 0x40);
#endif
#if defined(__i386__)
static_assert(offsetof(RacerSimulationTable, updateNitrous) == 0x44);
#endif
#if defined(__i386__)
static_assert(offsetof(RacerSimulationTable, advanceShift) == 0x48);
#endif
#if defined(__i386__)
static_assert(offsetof(RacerSimulationTable, requestGear) == 0x4c);
#endif
#if defined(__i386__)
static_assert(offsetof(RacerSimulationTable, readTorque) == 0x50);
#endif
#if defined(__i386__)
static_assert(offsetof(RacerSimulationOwnerTable, blocked) == 0x20);
#endif
#if defined(__i386__)
static_assert(offsetof(RacerSimulationOwnerTable, lean) == 0x28);
#endif
#if defined(__i386__)
static_assert(offsetof(RacerSimulationOwnerTable, mode) == 0xcc);
#endif
static_assert(offsetof(RacerControlRecord, nitrousLevel) == 0x21);
static_assert(offsetof(RacerControlRecord, shiftTimerScale) == 0x14);
static_assert(sizeof(RacerControlRecord) == 0x22);
#if defined(__i386__)
static_assert(offsetof(RacerControlSourceTable, record) == 8);
#endif
#if defined(__i386__)
static_assert(offsetof(RacerControlSourceTable, canDecideShift) == 0x40);
#endif
#if defined(__i386__)
static_assert(offsetof(RacerWheelSetTable, kind) == 8);
#endif
#if defined(__i386__)
static_assert(offsetof(RacerWheelSetTable, grounded) == 0x24);
#endif
#if defined(__i386__)
static_assert(offsetof(RacerWheelSetTable, load) == 0x30);
#endif
#if defined(__i386__)
static_assert(offsetof(RacerWheelSetTable, count) == 0x4c);
#endif
#if defined(__i386__)
static_assert(offsetof(RacerWheelSetTable, angularVelocity) == 0x50);
#endif
#if defined(__i386__)
static_assert(offsetof(RacerTorqueBoostTable, factor) == 4);
#endif
#if defined(__i386__)
static_assert(offsetof(RacerRpmWobbleTable, stop) == 8);
#endif
#if defined(__i386__)
static_assert(offsetof(RacerClutchCouplingTable, coupled) == 0x10);
#endif
static_assert(offsetof(RacerTransmissionRecord, lift) == 0x6c);
static_assert(offsetof(RacerTransmissionRecord, ratioTables) == 0);
static_assert(offsetof(RacerTransmissionRecord, frontLoad) == 0x70);
static_assert(offsetof(RacerTransmissionRecord, lowGearDrag) == 0x74);
static_assert(offsetof(RacerTransmissionRecord, finalDrive) == 0x80);
}  // namespace nfs::car
