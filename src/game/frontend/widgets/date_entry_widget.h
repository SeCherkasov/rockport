#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::frontend {

// The class whose vtable is at 0x008A1508 (constructor 0x005896F0), as its
// methods read it. Offsets are from the body at 0x00574E50; the size is not
// known (no allocation site read).
struct DateEntryWidget {
    static constexpr unsigned kDefaultYearCeiling = 2015;
    static const char* NFS_THISCALL DefaultTitle(void*);
    static unsigned NFS_THISCALL DefaultYearCeiling(void*);
    unsigned char pad_0[0xc];
    float field_c;
    float field_10;
    unsigned char pad_14[0x1c];
    void* field_30;
};

static_assert(offsetof(DateEntryWidget, field_c) == 0xc);
static_assert(offsetof(DateEntryWidget, field_10) == 0x10);
static_assert(offsetof(DateEntryWidget, field_30) == 0x30);

}  // namespace nfs::frontend
