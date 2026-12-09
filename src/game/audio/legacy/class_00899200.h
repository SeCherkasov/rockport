#pragma once

#include <cstddef>

namespace nfs::audio {

// The object behind the table 0x00899200: a growable array of 0x14-byte
// records (+0x04 block, +0x08 capacity, +0x0C count). The constructor at
// 0x004F72A0 plants 0x00899A24 at +0x00 and this table at +0x30 (0x004F7352);
// the body at 0x004F3FD0, in the table 0x00899A24, passes +0x30 to 0x004EA9B0
// (0x004F4123). The count at +0x0C is read both as int and as unsigned and
// stays At<>. The size is not known.
struct Class_00899200 {
    unsigned field_0;
    unsigned char* field_4;
    unsigned field_8;
};
static_assert(offsetof(Class_00899200, field_0) == 0x0);
static_assert(offsetof(Class_00899200, field_4) == 0x4);
static_assert(offsetof(Class_00899200, field_8) == 0x8);

}  // namespace nfs::audio
