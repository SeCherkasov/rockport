#pragma once

#include "core/original.h"
#include "game/math/calculation.h"
#include <cstddef>
#include <cstdint>

namespace nfs::car {

struct AutomaticTransmission;
struct AutomaticTransmissionTable {
    void* unk_00[2];
    int NFS_THISCALL (*count)(AutomaticTransmission*);
    void NFS_THISCALL (*select)(AutomaticTransmission*, int gear);
};
// Only the interface word at +0x4c is described, not its enclosing lifetime.
struct __attribute__((may_alias)) AutomaticTransmission {
    AutomaticTransmissionTable* volatile table;
    void Select(int gear) { table->select(this, gear); }
};

struct AutomaticShiftWheels;
struct AutomaticShiftWheelsTable {
    void* unk_00[2];
    unsigned NFS_THISCALL (*count)(AutomaticShiftWheels*);
    void* unk_0c[6];
    unsigned char NFS_THISCALL (*touching)(AutomaticShiftWheels*, int wheel);
    void* unk_28[2];
    math::Calculation NFS_THISCALL (*slip)(AutomaticShiftWheels*, int wheel);
    void* unk_34[7];
    math::Calculation NFS_THISCALL (*angularVelocity)(AutomaticShiftWheels*, int wheel);
    void* unk_54[5];
    math::Calculation NFS_THISCALL (*stageSample)(AutomaticShiftWheels*, unsigned index);
};
struct __attribute__((may_alias)) AutomaticShiftWheels {
    AutomaticShiftWheelsTable* volatile table;
    unsigned char Touching(int wheel) { return table->touching(this, wheel); }
    math::Calculation Slip(int wheel) { return table->slip(this, wheel); }
};

struct __attribute__((may_alias)) AutomaticEngineRecord {
    unsigned char unk_00[0x5c];
    volatile float idleRpm;
};

// The same schedule starts at Spline +0x74 and Traffic +0x6c.
// Gear-indexed native reads use wrapped 32-bit addresses, including the
// previous up-shift point addressed from the throttle word.
struct __attribute__((may_alias)) AutomaticShiftSchedule {
    volatile float throttle;
    volatile float upshiftRpm[10];
    volatile float downshiftRpm[10];
    volatile float angularVelocity;

    float Upshift(int gear) { return Indexed(upshiftRpm, gear); }
    float Downshift(int gear) { return Indexed(downshiftRpm, gear); }
    float PreviousUpshift(int gear) { return Indexed(&throttle, gear); }

private:
    static float Indexed(volatile float* base, int gear) {
        const std::uintptr_t address = reinterpret_cast<std::uintptr_t>(base) +
                                      static_cast<unsigned>(gear) * 4u;
        return *reinterpret_cast<volatile float*>(address);
    }
};
#if defined(__i386__)
static_assert(sizeof(AutomaticTransmission) == 4);
#endif
#if defined(__i386__)
static_assert(offsetof(AutomaticTransmissionTable, count) == 8);
#endif
#if defined(__i386__)
static_assert(offsetof(AutomaticTransmissionTable, select) == 0xc);
#endif
#if defined(__i386__)
static_assert(offsetof(AutomaticShiftWheelsTable, touching) == 0x24);
#endif
#if defined(__i386__)
static_assert(offsetof(AutomaticShiftWheelsTable, slip) == 0x30);
#endif
static_assert(offsetof(AutomaticEngineRecord, idleRpm) == 0x5c);
static_assert(offsetof(AutomaticShiftSchedule, upshiftRpm) == 4);
static_assert(offsetof(AutomaticShiftSchedule, downshiftRpm) == 0x2c);
static_assert(offsetof(AutomaticShiftSchedule, angularVelocity) == 0x54);
static_assert(sizeof(AutomaticShiftSchedule) == 0x58);

}  // namespace nfs::car
