#if defined(__x86_64__)
#include "game/car/powertrain/native_dragster.h"
#else
#pragma once

#include "core/original.h"
#include "game/car/powertrain/engine_shift_interfaces.h"
#include "game/car/powertrain/dragster_engine_simulation_interfaces.h"
#include "game/car/powertrain/dragster_shift_boost_interfaces.h"
#include "game/car/powertrain/dragster_lifecycle_interfaces.h"
#include <cstddef>

namespace nfs::car {

struct DragsterConstruction;
struct EngineShiftDriver;
struct EngineShiftControl;
union __attribute__((may_alias)) EngineShiftValue {
    volatile unsigned bits;
    volatile float value;
};

// EngineDragster, as its methods read it, from the object base.
// Fields are limited to proven reads/writes. The strength word has both
// raw event-payload and floating-point uses; its view keeps that alias.
// The constructor 0x006B3B30 stores the vtables at +0x0, +0x8, +0x4C, +0x54, +0x5C, +0x60, +0x68, +0x70, +0x78, +0x1AC, +0x1B4;
// a method that is a slot of a later table gets `this` that far above
// the base.
// It is built on EngineRacer (0x006B37B0, the first 0x1AC bytes);
// 0x006B3E80 allocates it with `push 0x1d4`.
struct EngineDragster {
    union {
        unsigned char pad_0[0x34];
        struct {
            unsigned char unk_00_constructor[8];
            volatile unsigned secondaryTable;
            unsigned char unk_0c_constructor[0x28];
        };
        struct {
            DragsterBoostStatusTable* volatile boostStatusTable;
            unsigned char unk_04_boost[0x30];
        };
    };
    union { void* field_34; EngineShiftDriver* volatile shiftDriver; void* volatile behaviorOwner; DragsterHeatDriver* volatile heatDriver; };
    unsigned char pad_38[0x10];
    union { void* field_48; EngineShiftControl* volatile shiftControl; DragsterHeatControl* volatile heatControl; };
    EngineGearbox gearbox;
    union {
        unsigned char unk_50[0x154];
        struct {
            unsigned char unk_50_constructor[0xc];
            volatile unsigned unk_5cTable;
            sim::RegisteredInterface unk_60Interface;
            sim::RegisteredInterface unk_68Interface;
            sim::RegisteredInterface unk_70Interface;
            DragsterHeatGate heatGate;
            unsigned char unk_7c_constructor[0x128];
        };
        struct {
            unsigned char unk_50_simulation[4];
            DragsterRpmTrack rpmTrack;
            unsigned char unk_58_simulation[0x14c];
        };
        struct {
            unsigned char unk_50_boost[0x110];
            DragsterShiftRangeRecord* volatile shiftRanges;
            unsigned char unk_164_boost[4];
            DragsterShiftBoostState shiftBoost;
            unsigned char unk_17c_boost[0x28];
        };
    };
    unsigned char field_1a4;
    unsigned char pad_1a5[0x3];
    unsigned field_1a8;
    union {
        unsigned char pad_1ac[0x10];
        struct {
            sim::RegisteredInterface boostListener;
            sim::RegisteredInterface torqueListener;
        };
        struct {
            unsigned char unk_1ac_factor[8];
            DragsterTorqueFactor torqueFactor;
            unsigned char unk_1b8_factor[4];
        };
    };
    union { unsigned field_1bc; EngineShiftValue shiftStrength; };
    volatile float bonusDuration;
    volatile float bonusStrength;
    union {
        unsigned char unk_1c8[8];
        struct {
            volatile float normalizedRpm;
            union { unsigned char unk_1cc[4]; volatile float torquePenalty;
                    volatile unsigned blownTorqueBits; };
        };
    };
    union { void* field_1d0; void* volatile heatStatusEntry; };

    void RefreshBehaviorBindings(const void* message);
    static void NFS_THISCALL RefreshBehaviorBindingsEntry(void*, const void* message);

    void Destroy();
    static void NFS_THISCALL DestroyEntry(void*);
    static void* NFS_THISCALL DeleteEntry(void*, unsigned flags);

    EngineDragster* Construct(DragsterConstructionOwner* owner);
    void ComputeHeat(volatile unsigned& originalStep);
    static void* NFS_THISCALL ConstructEntry(void*, unsigned owner);
    static void NFS_THISCALL ComputeHeatEntry(void*, float step);

    void Simulate(volatile unsigned& originalStep);
    static void NFS_THISCALL SimulateEntry(void*, unsigned step);

    int ShiftGear(volatile unsigned& incoming);
    static int NFS_THISCALL ShiftGearEntry(void*, int requestedGear);

    long double OptimalShiftRange(volatile unsigned& originalIndex);
    long double BoostedTorque(volatile unsigned& originalRpm);
    long double ShiftBonus(DragsterBonusArguments& arguments);
    void ResetShiftBoost();
    bool BlowShiftBoost();
    long double CurrentShiftBoost();
    static long double NFS_THISCALL OptimalShiftRangeEntry(void*, unsigned);
    static long double NFS_THISCALL BoostedTorqueEntry(void*, unsigned);
    static long double NFS_THISCALL ShiftBonusEntry(void*, unsigned, unsigned, unsigned);
    static unsigned NFS_THISCALL ResetShiftBoostEntry(void*);
    static bool NFS_THISCALL BlowShiftBoostEntry(void*);
    static long double NFS_THISCALL CurrentShiftBoostEntry(void* adjusted);

private:
    static void RefreshBehaviorBindingsOwned(EngineDragster*, const void* heldMessage);
    static void* DeleteIncoming(EngineDragster*, const volatile unsigned char* originalFlags);
    friend struct DragsterConstruction;
    void PublishDerivedTables();
    void InitializeDragsterState();
    bool HeatUpdateAllowed();
    void AdvanceShiftBonus(volatile unsigned& originalStep);
    void PublishRpmFraction(volatile unsigned& originalStep);
    void GrantPerfectShift();
    void PostShiftEvent(bool perfect, volatile unsigned& incoming);
};
static_assert(offsetof(EngineDragster, field_34) == 0x34);
static_assert(offsetof(EngineDragster, behaviorOwner) == 0x34);
static_assert(offsetof(EngineDragster, field_48) == 0x48);
static_assert(offsetof(EngineDragster, field_1a4) == 0x1a4);
static_assert(offsetof(EngineDragster, field_1a8) == 0x1a8);
static_assert(offsetof(EngineDragster, field_1bc) == 0x1bc);
static_assert(offsetof(EngineDragster, field_1d0) == 0x1d0);
static_assert(offsetof(EngineDragster, bonusDuration) == 0x1c0);
static_assert(offsetof(EngineDragster, bonusStrength) == 0x1c4);
static_assert(offsetof(EngineDragster, shiftDriver) == 0x34);
static_assert(offsetof(EngineDragster, shiftControl) == 0x48);
static_assert(offsetof(EngineDragster, gearbox) == 0x4c);
static_assert(offsetof(EngineDragster, rpmTrack) == 0x54);
static_assert(offsetof(EngineDragster, normalizedRpm) == 0x1c8);
static_assert(offsetof(EngineDragster, boostStatusTable) == 0);
static_assert(offsetof(EngineDragster, blownTorqueBits) == 0x1cc);
static_assert(offsetof(EngineDragster, shiftRanges) == 0x160);
static_assert(offsetof(EngineDragster, shiftBoost) == 0x168);
static_assert(offsetof(EngineDragster, shiftBoost) + offsetof(DragsterShiftBoostState, scale) == 0x174);
static_assert(offsetof(EngineDragster, shiftBoost) + offsetof(DragsterShiftBoostState, amount) == 0x178);
static_assert(offsetof(EngineDragster, torqueFactor) == 0x1b4);
static_assert(offsetof(EngineDragster, torquePenalty) == 0x1cc);
static_assert(offsetof(EngineDragster, secondaryTable) == 8);
static_assert(offsetof(EngineDragster, heatDriver) == 0x34);
static_assert(offsetof(EngineDragster, heatControl) == 0x48);
static_assert(offsetof(EngineDragster, unk_5cTable) == 0x5c);
static_assert(offsetof(EngineDragster, unk_60Interface) == 0x60);
static_assert(offsetof(EngineDragster, unk_68Interface) == 0x68);
static_assert(offsetof(EngineDragster, unk_70Interface) == 0x70);
static_assert(offsetof(EngineDragster, heatGate) == 0x78);
static_assert(offsetof(EngineDragster, boostListener) == 0x1ac);
static_assert(offsetof(EngineDragster, torqueListener) == 0x1b4);
static_assert(offsetof(EngineDragster, heatStatusEntry) == 0x1d0);
static_assert(sizeof(EngineDragster) == 0x1d4);

}  // namespace nfs::car

#endif
