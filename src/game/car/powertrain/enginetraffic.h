#if defined(__x86_64__)
#include "game/car/powertrain/native_traffic.h"
#else
#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/car/powertrain/automatic_gear_selection.h"
#include "game/car/powertrain/traffic_engine_interfaces.h"
#include "game/car/powertrain/traffic_engine_construction_interfaces.h"

namespace nfs::car {

// EngineTraffic, as its methods read it, from the object base.
// Existing legacy field names are retained for unchanged consumers.
// Automatic selection and simulation use the proven volatile fields/views.
// The constructor 0x006B4340 stores the vtables at +0x0, +0x8, +0x4C, +0x54, +0x5C;
// a method that is a slot of a later table gets `this` that far above
// the base.
// 0x006B6EB0 allocates it with `push 0x120`.
// The bytes at +0xD4, +0xE8 and +0xFC are the starts of the three records
// whose addresses 0x00693510 passes on (the constructor builds them there).
struct EngineTraffic {
    union {
        unsigned char pad_0[0x34];
        struct {
            volatile unsigned primaryTable;
            unsigned unk_04;
            volatile unsigned secondaryTable;
            unsigned char unk_0c[0x28];
        };
    };
    union { void* field_34; TrafficEngineVehicle* volatile simulationVehicle; TrafficConstructionOwner* volatile constructionOwner; };
    unsigned char pad_38[0xc];
    int field_44;
    unsigned char unk_48[0x4];
    union {
        struct { AutomaticTransmission transmission; void* field_50; };
        sim::RegisteredInterface shiftListener;
    };
    union {
        struct { unsigned char pad_54[0x4]; void* field_58; };
        sim::RegisteredInterface torqueListener;
    };
    union { unsigned char unk_5c[4]; volatile unsigned unk_5cTable; };
    volatile float driveTorque;
    union { int field_64; volatile int selectedGear; };
    union {
        unsigned char pad_68[0x58];
        struct {
            volatile float shiftHold;
            union { volatile unsigned throttleBits; volatile float throttle; };
            union {
                unsigned char unk_70[0x50];
                struct { float downshiftRpm[10]; float upshiftRpm[10]; };
            };
        };
    };
    union { float field_c0; volatile float angularVelocity; volatile unsigned angularVelocityBits; };
    union { unsigned char pad_c4[4]; volatile float targetAngularVelocity; };
    union { unsigned char field_c8; volatile unsigned char rpmLimited; };
    unsigned char pad_c9[0x3];
    union { void* field_cc; TrafficEngineSource* volatile simulationSource; };
    union { void* field_d0; TrafficEngineOwner* volatile simulationOwner; };
    union {
        struct {
            unsigned char field_d4;
            unsigned char pad_d5[0x7];
            union {
                void* field_dc;
                AutomaticEngineRecord* volatile automaticEngineRecord;
                TrafficEngineRecord* volatile simulationRecord;
            };
            unsigned char pad_e0[0x8];
            unsigned char field_e8;
            unsigned char pad_e9[0x7];
            union { void* field_f0; TrafficTransmissionRecord* volatile transmissionRecord; };
            unsigned char pad_f4[0x8];
            unsigned char field_fc;
            unsigned char pad_fd[0x13];
        };
        struct {
            attrib::CollectionHandle engineCollection;
            attrib::CollectionHandle transmissionCollection;
            attrib::CollectionHandle inductionCollection;
        };
    };
    union { volatile float displayRpm; volatile unsigned displayRpmBits; };
    union { int field_114; volatile float maxInductedTorque; };
    union { unsigned char pad_118[4]; volatile float boostCeilingRpm; };
    union { int field_11c; volatile float maxInductedPower; };

    AutomaticShiftSchedule& ShiftSchedule() {
        return *reinterpret_cast<AutomaticShiftSchedule*>(
            reinterpret_cast<unsigned char*>(this) + 0x6c);
    }
    void* TorqueCollection() { return &engineCollection; }
    EngineTraffic* Construct(TrafficConstructionSource* source);
    static void NFS_THISCALL BehaviorChangedEntry(EngineTraffic*, const void* message)
        __attribute__((force_align_arg_pointer, noipa));
    void Destroy();
    static void NFS_THISCALL DestroyEntry(void*);
    static void* NFS_THISCALL DeleteEntry(void*, unsigned flags);
    static void* NFS_THISCALL ConstructEntry(void*, unsigned source);
    void PublishTrafficTables();
    void InitializeTrafficState();
    void ResetInitialRpm();
    void Reset();
    void ChooseGearForDemand(volatile unsigned& originalDemand);
    static void NFS_THISCALL ResetEntry(void*);
    static void NFS_THISCALL ChooseGearForDemandEntry(void*, float demand);
    long double DifferentialAngularVelocity(unsigned& physicalReply);
    static long double NFS_THISCALL DifferentialAngularVelocityEntry(void*);
    long double HorsePower();
    long double GearRatio(const volatile unsigned& originalIndex);
    long double GearTorqueScale(const volatile unsigned& originalIndex);
    static long double NFS_THISCALL GearRatioEntry(EngineTraffic*, unsigned);
    static long double NFS_THISCALL GearTorqueScaleEntry(EngineTraffic*, unsigned);
    long double TorquePoint(unsigned rpmBits);
    long double BrakingTorque(TrafficBrakeArguments& incoming);
    long double ReadSpeedometer();
    static long double NFS_THISCALL HorsePowerEntry(void*);
    static long double NFS_THISCALL TorquePointEntry(void*, unsigned rpmBits);
    static long double NFS_THISCALL BrakingTorqueEntry(void*, unsigned scale, unsigned position);
    static long double NFS_THISCALL ReadSpeedometerEntry(void*);
    void RefreshShiftPoints();
    static void NFS_THISCALL RefreshShiftPointsEntry(void*);
    void Simulate(volatile unsigned& originalStep);
    static void NFS_THISCALL SimulateEntry(void*, unsigned step);
    unsigned SelectGear(const volatile unsigned& originalIndex);
    static unsigned NFS_THISCALL SelectGearEntry(void* transmission, unsigned index);
    static int NFS_THISCALL LastGearIndex(const AutomaticTransmission*);
    void AutoShift();
    static void NFS_THISCALL AutoShiftEntry(void*);
    void AdvanceShifting(volatile unsigned& originalStep);
    static void NFS_THISCALL AdvanceShiftingEntry(void*, unsigned step);

private:
    static void* DeleteIncoming(EngineTraffic* engine,
                                const volatile unsigned char* originalFlags);
};
static_assert(offsetof(EngineTraffic, field_34) == 0x34);
static_assert(offsetof(EngineTraffic, field_44) == 0x44);
static_assert(offsetof(EngineTraffic, field_50) == 0x50);
static_assert(offsetof(EngineTraffic, field_58) == 0x58);
static_assert(offsetof(EngineTraffic, field_64) == 0x64);
static_assert(offsetof(EngineTraffic, field_c0) == 0xc0);
static_assert(offsetof(EngineTraffic, field_c8) == 0xc8);
static_assert(offsetof(EngineTraffic, field_cc) == 0xcc);
static_assert(offsetof(EngineTraffic, field_d0) == 0xd0);
static_assert(offsetof(EngineTraffic, field_d4) == 0xd4);
static_assert(offsetof(EngineTraffic, field_dc) == 0xdc);
static_assert(offsetof(EngineTraffic, field_e8) == 0xe8);
static_assert(offsetof(EngineTraffic, field_f0) == 0xf0);
static_assert(offsetof(EngineTraffic, field_fc) == 0xfc);
static_assert(offsetof(EngineTraffic, field_114) == 0x114);
static_assert(offsetof(EngineTraffic, field_11c) == 0x11c);
static_assert(offsetof(EngineTraffic, selectedGear) == 0x64);
static_assert(offsetof(EngineTraffic, shiftHold) == 0x68);
static_assert(offsetof(EngineTraffic, transmission) == 0x4c);
static_assert(offsetof(EngineTraffic, automaticEngineRecord) == 0xdc);
static_assert(offsetof(EngineTraffic, driveTorque) == 0x60);
static_assert(offsetof(EngineTraffic, throttleBits) == 0x6c);
static_assert(offsetof(EngineTraffic, angularVelocity) == 0xc0);
static_assert(offsetof(EngineTraffic, targetAngularVelocity) == 0xc4);
static_assert(offsetof(EngineTraffic, rpmLimited) == 0xc8);
static_assert(offsetof(EngineTraffic, simulationSource) == 0xcc);
static_assert(offsetof(EngineTraffic, simulationOwner) == 0xd0);
static_assert(offsetof(EngineTraffic, simulationRecord) == 0xdc);
static_assert(offsetof(EngineTraffic, transmissionRecord) == 0xf0);
static_assert(offsetof(EngineTraffic, displayRpm) == 0x110);
static_assert(offsetof(EngineTraffic, boostCeilingRpm) == 0x118);
static_assert(offsetof(EngineTraffic, primaryTable) == 0);
static_assert(offsetof(EngineTraffic, secondaryTable) == 8);
static_assert(offsetof(EngineTraffic, shiftListener) == 0x4c);
static_assert(offsetof(EngineTraffic, torqueListener) == 0x54);
static_assert(offsetof(EngineTraffic, unk_5cTable) == 0x5c);
static_assert(offsetof(EngineTraffic, downshiftRpm) == 0x70);
static_assert(offsetof(EngineTraffic, upshiftRpm) == 0x98);
static_assert(offsetof(EngineTraffic, engineCollection) == 0xd4);
static_assert(offsetof(EngineTraffic, transmissionCollection) == 0xe8);
static_assert(offsetof(EngineTraffic, inductionCollection) == 0xfc);
static_assert(offsetof(EngineTraffic, maxInductedTorque) == 0x114);
static_assert(offsetof(EngineTraffic, maxInductedPower) == 0x11c);
static_assert(sizeof(EngineTraffic) == 0x120);

}  // namespace nfs::car

#endif
