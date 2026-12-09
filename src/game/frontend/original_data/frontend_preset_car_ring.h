#pragma once

#include "core/original_data/shared/objects.h"

namespace nfs::copy {

struct __attribute__((packed)) FrontendPresetCarRing {
    NfsPtr next;
    NfsPtr previous;
    uint8_t unk_08[4];
};
static_assert(sizeof(FrontendPresetCarRing) == sizeof(Bss_009B2BF4));
static_assert(offsetof(FrontendPresetCarRing, next) == offsetof(Bss_009B2BF4, field_00));
static_assert(offsetof(FrontendPresetCarRing, previous) == offsetof(Bss_009B2BF4, field_04));
static_assert(offsetof(FrontendPresetCarRing, unk_08) == offsetof(Bss_009B2BF4, unk_08));

extern FrontendPresetCarRing frontendPresetCarRing __asm__("frontendPresetCarRing");

namespace raw {
extern unsigned char frontendPresetCarRing[] __asm__("frontendPresetCarRing");
}  // namespace raw

namespace at {
inline constexpr unsigned frontendPresetCarRing = 0x009B2BF4u;
}  // namespace at

}  // namespace nfs::copy
