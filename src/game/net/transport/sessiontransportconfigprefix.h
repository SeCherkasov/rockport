#pragma once
#include <cstddef>

namespace nfs::net {
// The signed settings stored by 0x0083E5E0 and 0x0083ED50 and passed to
// transport factories by 0x0083E650. This prefix does not bound their values.
struct SessionTransportConfigPrefix {
    unsigned char unknown_00[0xc8];
    int field_c8;
    int field_cc;
    int field_d0;
};
static_assert(offsetof(SessionTransportConfigPrefix, field_c8) == 0xc8);
static_assert(offsetof(SessionTransportConfigPrefix, field_cc) == 0xcc);
static_assert(offsetof(SessionTransportConfigPrefix, field_d0) == 0xd0);
}  // namespace nfs::net
