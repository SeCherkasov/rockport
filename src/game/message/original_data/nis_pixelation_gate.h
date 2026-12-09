#pragma once

#include "core/original_data/shared/objects.h"

namespace nfs::copy {

struct __attribute__((packed)) NisPixelationEnableStorage {
    uint8_t enabled;
    uint8_t unk_01[3];
};
static_assert(sizeof(NisPixelationEnableStorage) == sizeof(Bss_009B0A74));
static_assert(offsetof(NisPixelationEnableStorage, enabled) == offsetof(Bss_009B0A74, unk_00));
static_assert(offsetof(NisPixelationEnableStorage, unk_01) == offsetof(Bss_009B0A74, unk_01));

extern NisPixelationEnableStorage nisPixelationEnableStorage __asm__("nisPixelationEnableStorage");

namespace raw {
extern unsigned char nisPixelationEnableStorage[] __asm__("nisPixelationEnableStorage");
}  // namespace raw

namespace at {
inline constexpr unsigned nisPixelationEnableStorage = 0x009B0A74u;
}  // namespace at

}  // namespace nfs::copy
