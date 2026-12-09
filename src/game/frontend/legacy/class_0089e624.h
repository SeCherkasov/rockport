#pragma once

#include <cstddef>

namespace nfs::frontend {

// The class whose vtable is at 0x0089E624.
// The table holds 0x0052D420.
// Offsets are from the body at 0x0052D420;
// the size is not known.
struct Class_0089E624 {
    unsigned char pad_0[0xb4];
    unsigned char field_b4;
};

static_assert(offsetof(Class_0089E624, field_b4) == 0xb4);

}  // namespace nfs::frontend
