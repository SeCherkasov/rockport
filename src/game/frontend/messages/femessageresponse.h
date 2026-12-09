#pragma once

#include "core/original.h"

#include <cstddef>

namespace nfs::frontend {

// FEMessageResponse, as its methods read it. Offsets are from the bodies at
// 0x005B0140; the size is not known (no constructor read).
struct FEMessageResponse {
    // Starts at the following record, with nesting depth one. The last
    // record returns the held count without reading the response array.
    unsigned FindClosingResponse(unsigned index) const
        __attribute__((noipa));
    static unsigned NFS_THISCALL FindClosingResponseEntry(
        const FEMessageResponse* self, unsigned index)
        __attribute__((noipa, force_align_arg_pointer));

    unsigned char pad_0[0x10];
    unsigned field_10;
    unsigned char* field_14;
};

static_assert(offsetof(FEMessageResponse, field_10) == 0x10);
static_assert(offsetof(FEMessageResponse, field_14) == 0x14);

}  // namespace nfs::frontend
