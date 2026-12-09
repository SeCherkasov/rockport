#pragma once

#include "core/original_data/shared/objects.h"

namespace nfs::copy {

struct DebugWorldActivity {
    uint8_t active;
    uint8_t unk_01[3];
};
static_assert(sizeof(DebugWorldActivity) == sizeof(Bss_009B0904));
static_assert(offsetof(DebugWorldActivity, active) == 0);

extern DebugWorldActivity debugWorldActivity __asm__("debugWorldActivity");

namespace raw {
extern unsigned char debugWorldActivity[] __asm__("debugWorldActivity");
}  // namespace raw

namespace at {
inline constexpr unsigned debugWorldActivity = 0x009B0904u;
}  // namespace at
}  // namespace nfs::copy
