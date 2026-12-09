#pragma once

#include <cstdint>
#include "game/containers/policy_array.h"

namespace nfs::copy {

struct ImpactObjectRegistryStorage {
    ::nfs::array::Array entries;
    uint8_t unk_10[0x180];
};
static_assert(offsetof(ImpactObjectRegistryStorage, entries) == 0);
static_assert(offsetof(ImpactObjectRegistryStorage, unk_10) == 0x10);
static_assert(sizeof(ImpactObjectRegistryStorage) == 0x190);

extern ImpactObjectRegistryStorage impactObjectRegistry __asm__("impactObjectRegistry");

namespace raw {
extern unsigned char impactObjectRegistry[] __asm__("impactObjectRegistry");
}  // namespace raw

namespace at {
inline constexpr unsigned impactObjectRegistry = 0x0092C8F8u;
}  // namespace at

}  // namespace nfs::copy
