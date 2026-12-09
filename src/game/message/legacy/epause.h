#pragma once

#include <cstddef>

namespace nfs::message {

// EPause, as its methods read it. Offsets and types are from the bodies at
// 0x00623A90; the size is not proven, so it is not asserted.
struct EPause {
    unsigned field_0;
    unsigned field_4;
    void* field_8;
    unsigned field_c;
    unsigned field_10;
};

static_assert(offsetof(EPause, field_0) == 0x0);
static_assert(offsetof(EPause, field_4) == 0x4);
static_assert(offsetof(EPause, field_8) == 0x8);
static_assert(offsetof(EPause, field_c) == 0xc);
static_assert(offsetof(EPause, field_10) == 0x10);

}  // namespace nfs::message
