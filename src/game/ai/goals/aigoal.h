#pragma once

#include <cstddef>

namespace nfs::ai {

// AIGoal, as its methods read it, from the object base.
// Every offset is proven by a body that reads or writes it; a word read
// under two types stays At<> in the bodies and is not a field here.
// The size is not known here.
// Every derived goal stores its vtable at +0x0 (0x0043B5C0 and its
// neighbours), so ChooseAction, slot 1 of each, gets the base.
struct AIGoal {
    unsigned char pad_0[0x4];
    void* field_4;
    unsigned char pad_8[0x4];
    void* field_c;
    unsigned char pad_10[0x4];
    void* field_14;
};
static_assert(offsetof(AIGoal, field_4) == 0x4);
static_assert(offsetof(AIGoal, field_c) == 0xc);
static_assert(offsetof(AIGoal, field_14) == 0x14);

}  // namespace nfs::ai
