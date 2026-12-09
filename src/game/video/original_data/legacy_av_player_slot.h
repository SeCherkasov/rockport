#pragma once

#include "core/original_data/shared/objects.h"

namespace nfs::copy {

struct LegacyAvPlayerSlot {
    NfsPtr player;
    uint8_t unk_04[4];
};
static_assert(sizeof(LegacyAvPlayerSlot) == offsetof(Bss_009BDD58, unk_08));
static_assert(offsetof(LegacyAvPlayerSlot, player) == offsetof(Bss_009BDD58, field_00));
extern LegacyAvPlayerSlot legacyAvPlayerSlot __asm__("legacyAvPlayerSlot");

namespace raw {
extern unsigned char legacyAvPlayerSlot[] __asm__("legacyAvPlayerSlot");
}  // namespace raw

namespace at {
inline constexpr unsigned legacyAvPlayerSlot = 0x009BDD58u;
}  // namespace at
}  // namespace nfs::copy
