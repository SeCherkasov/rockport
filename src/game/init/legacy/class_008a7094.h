#pragma once

#include <cstddef>

namespace nfs::init {

// The object behind the table 0x008A7094: the constructor at 0x006235D0
// plants it at +0x00 (0x00623601) after the size word at +0x04. The size is
// not known (no allocation site read).
struct Class_008A7094 {
    unsigned field_0;
    unsigned field_4;
};
static_assert(offsetof(Class_008A7094, field_0) == 0x0);
static_assert(offsetof(Class_008A7094, field_4) == 0x4);

}  // namespace nfs::init
