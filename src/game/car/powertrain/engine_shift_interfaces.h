#pragma once

#include "core/original.h"
#include "game/math/calculation.h"
#include <cstddef>

namespace nfs::car {
struct EngineRacer;
// Only the whole-engine slot used to commit a gear is specified here.
struct EngineGearChangeTable {
    void* unk_00[12];
    unsigned NFS_THISCALL (*ratioForGear)(EngineRacer*, int);
};
struct EngineGearbox;
struct EngineGearboxTable {
    void* unk_00;
    int NFS_THISCALL (*current)(EngineGearbox*);
    int NFS_THISCALL (*count)(EngineGearbox*);
    void* unk_0c[6];
    math::Calculation NFS_THISCALL (*ratioChange)(EngineGearbox*, int, int);
    unsigned NFS_THISCALL (*pendingRatio)(const EngineGearbox*);
    int NFS_THISCALL (*shiftGrade)(EngineGearbox*);
};
// Common prefix of the gearbox interface embedded at +0x4c.
struct __attribute__((may_alias)) EngineGearbox {
    EngineGearboxTable* volatile table;
    static unsigned NFS_THISCALL FixedPendingRatio(const EngineGearbox*);
    int Count() { return table->count(this); }
    int Current() { return table->current(this); }
    int ShiftGrade() { return table->shiftGrade(this); }
    math::Calculation RatioChange(int from, int to) {
        return table->ratioChange(this, from, to);
    }
};
struct EngineShiftDriver;
struct EngineShiftDriverTable {
    void* unk_00[9];
    unsigned char NFS_THISCALL (*canGrade)(EngineShiftDriver*);
};
struct __attribute__((may_alias)) EngineShiftDriver {
    EngineShiftDriverTable* volatile table;
    unsigned unk_04;
    volatile unsigned ownerKey;
    unsigned char CanGrade() { return table->canGrade(this); }
};
struct EngineShiftControl;
struct EngineShiftControlTable {
    void* unk_00[8];
    unsigned char NFS_THISCALL (*limitedGears)(EngineShiftControl*);
};
struct __attribute__((may_alias)) EngineShiftControl {
    EngineShiftControlTable* volatile table;
    unsigned char LimitedGears() { return table->limitedGears(this); }
};
#if defined(__i386__)
static_assert(offsetof(EngineGearChangeTable, ratioForGear) == 0x30);
#endif
#if defined(__i386__)
static_assert(sizeof(EngineGearbox) == 4);
#endif
#if defined(__i386__)
static_assert(offsetof(EngineGearboxTable, current) == 4);
#endif
#if defined(__i386__)
static_assert(offsetof(EngineGearboxTable, count) == 8);
#endif
#if defined(__i386__)
static_assert(offsetof(EngineGearboxTable, ratioChange) == 0x24);
#endif
#if defined(__i386__)
static_assert(offsetof(EngineGearboxTable, pendingRatio) == 0x28);
#endif
#if defined(__i386__)
static_assert(offsetof(EngineGearboxTable, shiftGrade) == 0x2c);
#endif
#if defined(__i386__)
static_assert(offsetof(EngineShiftDriverTable, canGrade) == 0x24);
#endif
#if defined(__i386__)
static_assert(offsetof(EngineShiftDriver, ownerKey) == 8);
#endif
#if defined(__i386__)
static_assert(offsetof(EngineShiftControlTable, limitedGears) == 0x20);
#endif
}
