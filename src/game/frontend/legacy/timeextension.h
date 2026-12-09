#pragma once

#include <cstddef>

namespace nfs::frontend {

// TimeExtension, counted from the start of the object. The constructor
// (0x005A0060) puts the primary table 0x008A247C at +0x0 and the secondary
// table 0x008A2470 at +0x30. 0x0057B780 (slot 1 of 0x008A247C) gets the
// start; 0x0057BAF0 (slot 2 of 0x008A2470) gets this+0x30 and writes +0x40
// and +0x44 of the object. +0x40 is written there as a word and read by
// 0x0057B780 as a float, so it stays At<>. The size is not known.
struct TimeExtension {
    unsigned char pad_0[0x3c];
    float field_3c;
    unsigned char pad_40[0x4];
    unsigned field_44;
};
static_assert(offsetof(TimeExtension, field_3c) == 0x3c);
static_assert(offsetof(TimeExtension, field_44) == 0x44);

}  // namespace nfs::frontend
