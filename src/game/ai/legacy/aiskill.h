#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::ai {

// AISkill, as its methods read it. Offsets are from the bodies at
// 0x007AC150; `this` is the object itself in each. The size is not known.
struct AISkill {
    static void NFS_THISCALL Draw(AISkill* self);
    unsigned char pad_0[0x2c];
    void* field_2c;
    void* field_30;

private:
    static unsigned SkillLabel(unsigned char value);
};
static_assert(offsetof(AISkill, field_2c) == 0x2c);
static_assert(offsetof(AISkill, field_30) == 0x30);

}  // namespace nfs::ai
