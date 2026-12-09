#pragma once

#include <cstddef>

namespace nfs::car {

// CarPart, as its methods read it. Offsets are from the bodies at 0x00739860,
// 0x0074D070, 0x0074D0D0, 0x0074D190, 0x00751540; the size is not known (no
// constructor read). A field is declared only where every body reads it as one
// type; the rest stay At<>.
// Further offsets are from the bodies at 0x0074D190.
struct CarPart {
    // 0x00747D87/8B: two unsigned halves of the identifier.
    unsigned short field_0;
    unsigned short field_2;
    // 0x00747D60 sign extends the kind; 0x00747D97 reads packed bits.
    signed char field_4;
    unsigned char field_5;
    unsigned char field_6;
    unsigned char field_7;
    unsigned char pad_8[0x2];
    short field_a;
    unsigned short field_c;
};
static_assert(offsetof(CarPart, field_0) == 0x0);
static_assert(offsetof(CarPart, field_2) == 0x2);
static_assert(offsetof(CarPart, field_4) == 0x4);
static_assert(offsetof(CarPart, field_5) == 0x5);
static_assert(offsetof(CarPart, field_6) == 0x6);
static_assert(offsetof(CarPart, field_7) == 0x7);
static_assert(offsetof(CarPart, field_c) == 0xc);
static_assert(offsetof(CarPart, field_a) == 0xa);

}  // namespace nfs::car
