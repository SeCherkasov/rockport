#pragma once

#include <cstddef>

namespace nfs::frontend {

// The class whose vtable is at 0x008A171C, as its methods read it. The
// table: the instructions at 0x0058E2DB, 0x005A9592 carry it as an
// immediate; its slot 1 is 0x005A1C90. Offsets are from the body at
// 0x005A1C90; the size is not known.
struct Class_008A171C {
    unsigned char pad_0[0x14];
    void* field_14;
    void* field_18;
    void* field_1c;
    void* field_20;
    void* field_24;
};
static_assert(offsetof(Class_008A171C, field_14) == 0x14);
static_assert(offsetof(Class_008A171C, field_18) == 0x18);
static_assert(offsetof(Class_008A171C, field_1c) == 0x1c);
static_assert(offsetof(Class_008A171C, field_20) == 0x20);
static_assert(offsetof(Class_008A171C, field_24) == 0x24);

}  // namespace nfs::frontend
