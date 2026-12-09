#pragma once

#include <cstddef>

namespace nfs::ai {

// AIGoalNone, as its methods read it (constructor 0x0043B5C0). Offsets
// written with two types stay At<> in the bodies and are not fields here.
// The size is not known here.
struct AIGoalNone {
    unsigned field_0;
    unsigned field_4;
    unsigned char pad_8[0x4];
    void* field_c;
    unsigned field_10;
    unsigned field_14;
};

static_assert(offsetof(AIGoalNone, field_0) == 0x0);
static_assert(offsetof(AIGoalNone, field_4) == 0x4);
static_assert(offsetof(AIGoalNone, field_c) == 0xc);
static_assert(offsetof(AIGoalNone, field_10) == 0x10);
static_assert(offsetof(AIGoalNone, field_14) == 0x14);

}  // namespace nfs::ai
