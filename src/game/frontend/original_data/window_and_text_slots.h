#pragma once

#include "core/original_data/shared/objects.h"

namespace nfs::copy {

extern uint32_t frontendWindowActive __asm__("frontendWindowActive");

using WideTextCopyBuffer = uint16_t[0x40];
static_assert(sizeof(WideTextCopyBuffer) + offsetof(Bss_009BDD58, unk_08) == sizeof(Bss_009BDD58));
extern WideTextCopyBuffer wideTextCopyBuffer __asm__("wideTextCopyBuffer");

namespace raw {
extern unsigned char frontendWindowActive[] __asm__("frontendWindowActive");
extern unsigned char wideTextCopyBuffer[] __asm__("wideTextCopyBuffer");
}  // namespace raw

namespace at {
inline constexpr unsigned frontendWindowActive = 0x00982BECu;
inline constexpr unsigned wideTextCopyBuffer = 0x009BDD60u;
}  // namespace at
}  // namespace nfs::copy
