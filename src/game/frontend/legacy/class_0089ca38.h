#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::frontend {

// The class whose vtable is at 0x0089CA38 (constructor 0x00522540), as its
// methods read it. Offsets are from the body at 0x00522570; the size is not
// known (no allocation site read).
struct Class_0089CA38 {
    unsigned char pad_0[0x2c];
    void* field_2c;
    void* field_30;

    static void NFS_THISCALL RefreshMaskedName(Class_0089CA38* row);

private:
    static void PublishNameField(void* node, unsigned tag);
};

static_assert(offsetof(Class_0089CA38, field_2c) == 0x2c);
static_assert(offsetof(Class_0089CA38, field_30) == 0x30);

}  // namespace nfs::frontend
