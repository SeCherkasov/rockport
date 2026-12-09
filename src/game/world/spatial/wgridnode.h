#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::world {

// WGridNode, as its methods read it. Offsets
// written with two types stay At<> in the bodies and are not fields here.
// The size is not known here.
struct WGridNode {
    static void NFS_THISCALL __attribute__((force_align_arg_pointer)) AddDynamic(
        WGridNode* self, void* first, void* second);
    static void NFS_THISCALL __attribute__((force_align_arg_pointer)) RemoveDynamic(
        WGridNode* self, void* first, void* second);

    unsigned char* field_0;
};

static_assert(offsetof(WGridNode, field_0) == 0x0);

}  // namespace nfs::world
