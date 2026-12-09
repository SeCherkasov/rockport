#pragma once

#include <cstddef>

namespace nfs::frontend {

// UIOnlinePersonalRankings, as its methods read it. Offsets are from the
// bodies at 0x0054B730; the size is not known (no allocation site read).
// The fields at +0x30, +0x7C, +0x84, +0xAC, +0xB4, +0xDC, +0xE4 are from
// the bodies at 0x0053D1D0, 0x00791B70.
struct UIOnlinePersonalRankings {
    unsigned char pad_0[0x10];
    void* field_10;
    unsigned char pad_14[0x18];
    void* field_2c;
    unsigned char field_30;
    unsigned char pad_31[0xf];
    int field_40;
    unsigned char pad_44[0x38];
    unsigned field_7c;
    unsigned char pad_80[0x4];
    unsigned field_84;
    unsigned char pad_88[0x24];
    unsigned field_ac;
    unsigned char pad_b0[0x4];
    unsigned field_b4;
    unsigned char pad_b8[0x24];
    unsigned field_dc;
    unsigned char pad_e0[0x4];
    unsigned field_e4;
    unsigned char pad_e8[0x18c];
    int field_274;
    int field_278;
    int field_27c;
    int field_280;
};

static_assert(offsetof(UIOnlinePersonalRankings, field_10) == 0x10);
static_assert(offsetof(UIOnlinePersonalRankings, field_2c) == 0x2c);
static_assert(offsetof(UIOnlinePersonalRankings, field_30) == 0x30);
static_assert(offsetof(UIOnlinePersonalRankings, field_40) == 0x40);
static_assert(offsetof(UIOnlinePersonalRankings, field_7c) == 0x7c);
static_assert(offsetof(UIOnlinePersonalRankings, field_84) == 0x84);
static_assert(offsetof(UIOnlinePersonalRankings, field_ac) == 0xac);
static_assert(offsetof(UIOnlinePersonalRankings, field_b4) == 0xb4);
static_assert(offsetof(UIOnlinePersonalRankings, field_dc) == 0xdc);
static_assert(offsetof(UIOnlinePersonalRankings, field_e4) == 0xe4);
static_assert(offsetof(UIOnlinePersonalRankings, field_274) == 0x274);
static_assert(offsetof(UIOnlinePersonalRankings, field_278) == 0x278);
static_assert(offsetof(UIOnlinePersonalRankings, field_27c) == 0x27c);
static_assert(offsetof(UIOnlinePersonalRankings, field_280) == 0x280);

}  // namespace nfs::frontend
