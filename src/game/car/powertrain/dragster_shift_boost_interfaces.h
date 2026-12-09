#pragma once

#include "core/original.h"
#include "game/math/calculation.h"
#include <cstddef>
#include <cstdint>

namespace nfs::car {
struct EngineDragster;
struct DragsterBoostStatusTable {
    void* unk_00[4];
    unsigned char NFS_THISCALL (*blocked)(EngineDragster*);
};
struct DragsterTorqueFactor;
struct DragsterTorqueFactorTable {
    void* unk_00;
    math::Calculation NFS_THISCALL (*factor)(DragsterTorqueFactor*);
};
struct __attribute__((may_alias)) DragsterTorqueFactor {
    DragsterTorqueFactorTable* volatile table;
#if defined(__x86_64__)
    EngineDragster* owner;
#endif
    math::Calculation Read() { return table->factor(this); }
};
// Only the array address and width read by 692F10 are established. The
// collection's count remains the existing GetLength provider's responsibility.
struct __attribute__((may_alias)) DragsterShiftRangeRecord {
    unsigned char unk_00[0x78];
    volatile float width;
    volatile const float* Sample(unsigned index) {
        const auto address = reinterpret_cast<std::uintptr_t>(this);
        return reinterpret_cast<volatile const float*>(address + 8u + index * 4u);
    }
};
struct DragsterShiftBoostState {
    void* unk_00;
    unsigned char unk_04[8];
    volatile float scale;
    volatile float amount;
};
struct __attribute__((may_alias)) DragsterBonusArguments {
    volatile unsigned speed;
    volatile unsigned from;
    volatile unsigned to;
};
#if defined(__i386__)
static_assert(offsetof(DragsterBoostStatusTable, blocked) == 0x10);
#endif
#if defined(__i386__)
static_assert(offsetof(DragsterTorqueFactorTable, factor) == 4);
#endif
#if defined(__i386__)
static_assert(sizeof(DragsterTorqueFactor) == 4);
#endif
#if defined(__i386__)
static_assert(offsetof(DragsterShiftRangeRecord, width) == 0x78);
#endif
#if defined(__i386__)
static_assert(offsetof(DragsterShiftBoostState, scale) == 0xc);
#endif
#if defined(__i386__)
static_assert(offsetof(DragsterShiftBoostState, amount) == 0x10);
#endif
#if defined(__i386__)
static_assert(sizeof(DragsterShiftBoostState) == 0x14);
#endif
#if defined(__i386__)
static_assert(sizeof(DragsterBonusArguments) == 12);
#endif
}  // namespace nfs::car
