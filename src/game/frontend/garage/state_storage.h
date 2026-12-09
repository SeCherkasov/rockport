#pragma once

#include "game/frontend/garage/carcustomizemanager.h"

namespace nfs::copy {

struct PublishedGarageRideFlag { unsigned char value; unsigned char unk_01[3]; };
struct CarCustomizationStorage { frontend::CarCustomizeManager manager; unsigned unk_1c4; };
static_assert(sizeof(PublishedGarageRideFlag) == 4);
static_assert(__builtin_offsetof(CarCustomizationStorage, manager) == 0);
static_assert(sizeof(CarCustomizationStorage) == 0x1c8);

extern PublishedGarageRideFlag publishedGarageRideFlag __asm__("publishedGarageRideFlag");
extern CarCustomizationStorage carCustomizationStorage __asm__("carCustomizationStorage");

namespace raw {
extern unsigned char publishedGarageRideFlag[] __asm__("publishedGarageRideFlag");
extern unsigned char carCustomizationStorage[] __asm__("carCustomizationStorage");
}

namespace at {
inline constexpr unsigned publishedGarageRideFlag = 0x009b9e64u;
inline constexpr unsigned carCustomizationStorage = 0x009b9ec0u;
}

}  // namespace nfs::copy
