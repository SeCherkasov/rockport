#pragma once

#include <cstddef>

namespace nfs::frontend {

// BustedMeter, from the start of the object. The constructor at 0x005A01D0
// plants the table 0x008A2484 at +0x00 and 0x008A248C at +0x30, and clears
// the bytes at +0x50 and +0x51. The body at 0x005A02A0 stands only in the
// second table (slot 4) and is entered with `this` at +0x30. The size is not
// known (no allocation site read).
struct BustedMeter {
    unsigned char pad_0[0x50];
    unsigned char field_50;
    unsigned char field_51;
};

static_assert(offsetof(BustedMeter, field_50) == 0x50);
static_assert(offsetof(BustedMeter, field_51) == 0x51);

}  // namespace nfs::frontend
