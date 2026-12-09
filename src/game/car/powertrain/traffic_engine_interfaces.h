#pragma once

#include "core/original.h"
#include "game/math/calculation.h"
#include "game/attrib/collections/array.h"
#include "game/car/powertrain/engine_drivetrain.h"
#include <cstddef>

namespace nfs::car {
// These are borrowed prefixes read by EngineTraffic::Simulate, not complete
// provider objects or ownership descriptions.
struct __attribute__((may_alias)) TrafficThrottleRecord {
    unsigned char unk_00[0x14];
    volatile unsigned throttleBits;
};
struct TrafficEngineSource;
struct TrafficEngineSourceTable {
    void* unk_00[2];
    TrafficThrottleRecord* NFS_THISCALL (*record)(TrafficEngineSource*);
};
struct __attribute__((may_alias)) TrafficEngineSource {
    TrafficEngineSourceTable* volatile table;
    TrafficThrottleRecord* Record() { return table->record(this); }
};
struct TrafficEngineOwner;
struct TrafficEngineOwnerTable {
    void* unk_00[2];
    int NFS_THISCALL (*kind)(TrafficEngineOwner*);
};
struct __attribute__((may_alias)) TrafficEngineOwner {
    TrafficEngineOwnerTable* volatile table;
    int Kind() { return table->kind(this); }
};
struct TrafficEngineBody;
struct TrafficEngineBodyTable {
    void* unk_00[15];
    void NFS_THISCALL (*readProbe)(TrafficEngineBody*, float*);
};
struct __attribute__((may_alias)) TrafficEngineBody {
    TrafficEngineBodyTable* volatile table;
    void ReadProbe(float* probe) { table->readProbe(this, probe); }
};
struct TrafficEngineVehicle;
struct TrafficEngineVehicleTable {
    void* unk_00[21];
    TrafficEngineBody* NFS_THISCALL (*body)(TrafficEngineVehicle*);
};
struct __attribute__((may_alias)) TrafficEngineVehicle {
    TrafficEngineVehicleTable* volatile table;
    TrafficEngineBody* Body() { return table->body(this); }
};
struct __attribute__((may_alias)) TrafficEngineRecord {
    union {
        unsigned char unk_00[0x58];
        struct {
            unsigned char unk_00_braking[0x3c];
            attrib::Array brakingSamples;
            unsigned char unk_44_braking[0x10];
            volatile float brakingStartRpm;
        };
    };
    volatile float redlineRpm;
    volatile float idleRpm;
};
struct __attribute__((may_alias)) TrafficTransmissionRecord {
    union {
        unsigned char unk_00[0x6c];
        TransmissionRatioTables ratioTables;
        struct { attrib::Array gearRatios; unsigned char unk_08[0x64]; };
    };
    volatile unsigned boostBits;
    union { unsigned char unk_70[0x10];
            struct { volatile float frontLoad; unsigned char unk_74[0xc]; }; };
    volatile unsigned finalDriveBits;
};
// The braking routine borrows both original incoming DWORD cells. Position
// becomes native count/index/sample/result scratch; scale is read after callbacks.
struct __attribute__((may_alias)) TrafficBrakeArguments {
    volatile unsigned scale;
    volatile unsigned position;
};
struct TrafficGearMeter;
struct TrafficGearMeterTable {
    void* unk_00[2];
    unsigned NFS_THISCALL (*gear)(TrafficGearMeter*);
};
struct __attribute__((may_alias)) TrafficGearMeter {
    TrafficGearMeterTable* volatile table;
    unsigned Gear() { return table->gear(this); }
};
struct TrafficRpmMeter;
struct TrafficRpmMeterTable {
    void* unk_00[2];
    math::Calculation NFS_THISCALL (*rpm)(TrafficRpmMeter*);
};
struct __attribute__((may_alias)) TrafficRpmMeter {
    TrafficRpmMeterTable* volatile table;
    math::Calculation Rpm() { return table->rpm(this); }
};
static_assert(sizeof(TrafficBrakeArguments) == 8);
static_assert(offsetof(TrafficBrakeArguments, position) == 4);
#if defined(__i386__)
static_assert(offsetof(TrafficGearMeterTable, gear) == 8);
#endif
#if defined(__i386__)
static_assert(offsetof(TrafficRpmMeterTable, rpm) == 8);
#endif
static_assert(offsetof(TrafficEngineRecord, brakingSamples) == 0x3c);
static_assert(offsetof(TrafficEngineRecord, brakingStartRpm) == 0x54);
static_assert(offsetof(TrafficThrottleRecord, throttleBits) == 0x14);
#if defined(__i386__)
static_assert(offsetof(TrafficEngineSourceTable, record) == 8);
#endif
#if defined(__i386__)
static_assert(offsetof(TrafficEngineOwnerTable, kind) == 8);
#endif
#if defined(__i386__)
static_assert(offsetof(TrafficEngineBodyTable, readProbe) == 0x3c);
#endif
#if defined(__i386__)
static_assert(offsetof(TrafficEngineVehicleTable, body) == 0x54);
#endif
static_assert(offsetof(TrafficEngineRecord, redlineRpm) == 0x58);
static_assert(offsetof(TrafficEngineRecord, idleRpm) == 0x5c);
static_assert(offsetof(TrafficTransmissionRecord, gearRatios) == 0);
#if defined(__i386__)
static_assert(offsetof(TrafficTransmissionRecord, ratioTables) == 0);
#endif
static_assert(offsetof(TrafficTransmissionRecord, boostBits) == 0x6c);
static_assert(offsetof(TrafficTransmissionRecord, finalDriveBits) == 0x80);
}  // namespace nfs::car
