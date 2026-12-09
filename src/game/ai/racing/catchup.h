#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::ai {

// CatchUp, as its methods read it. Offsets are from the bodies at 0x007AC1D0,
// 0x007AC230; the size is not known (no constructor read).
struct CatchUp {
    static void NFS_THISCALL Draw(CatchUp* self);
    unsigned char pad_0[0x2a];
    unsigned char field_2a;
    unsigned char pad_2b[0x1];
    void* field_2c;
    void* field_30;
};

static_assert(offsetof(CatchUp, field_2a) == 0x2a);
static_assert(offsetof(CatchUp, field_2c) == 0x2c);
static_assert(offsetof(CatchUp, field_30) == 0x30);

}  // namespace nfs::ai
