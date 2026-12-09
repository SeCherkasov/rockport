#pragma once

#include <cstddef>

namespace nfs::frontend {

// HudElement, as its methods read it. Offsets are from the bodies at
// 0x005793F0; the size is not known (no constructor read).
struct HudElement {
    unsigned char pad_0[0x8];
    void* field_8;
    unsigned char pad_c[0xc];
    unsigned field_18;
    unsigned field_1c;
    unsigned field_20;
    unsigned field_24;
};

static_assert(offsetof(HudElement, field_8) == 0x8);
static_assert(offsetof(HudElement, field_18) == 0x18);
static_assert(offsetof(HudElement, field_1c) == 0x1c);
static_assert(offsetof(HudElement, field_20) == 0x20);
static_assert(offsetof(HudElement, field_24) == 0x24);

}  // namespace nfs::frontend
