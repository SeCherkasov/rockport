#pragma once

#include <cstddef>

namespace nfs::frontend {

// The class whose vtable is at 0x008B751C, as its methods read it, from the
// pointer to the table. The table is proven by the bodies: 0x007A9F20 stores
// the table in [this] (at 0x007A9F2A); 0x007A9F60 stores the table in [this]
// (at 0x007A9F68). Offsets are from the bodies at 0x007A9F20, 0x007A9F60; the
// 0x18-byte allocation and link stores are at 0x007B5986..0x007B59BF.
struct Class_008B751C {
    unsigned field_0;
    void* field_4;  // Next link, 0x007B58BA. Links point four bytes into nodes.
    void* field_8;  // Previous link, 0x007B58BD. May be the root sentinel.
    void* field_c;  // Owned entry copy, 0x007A9F30/0x007A9F63.
    void* field_10;  // Owned saved record, 0x007A9F33/0x007A9F76.
    unsigned char field_14;
    unsigned char unk_15[3];
};
static_assert(offsetof(Class_008B751C, field_0) == 0x0);
static_assert(offsetof(Class_008B751C, field_4) == 0x4);
static_assert(offsetof(Class_008B751C, field_8) == 0x8);
static_assert(offsetof(Class_008B751C, field_c) == 0xc);
static_assert(offsetof(Class_008B751C, field_10) == 0x10);
static_assert(sizeof(Class_008B751C) == 0x18);
static_assert(offsetof(Class_008B751C, field_14) == 0x14);

}  // namespace nfs::frontend
