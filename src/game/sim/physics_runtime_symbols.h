#pragma once

#include "core/original_data/copy.h"
#include "core/original_data/location.h"

namespace nfs::copy::raw {
extern unsigned char rigidBodyTypeName[] __asm__("rigidBodyTypeName");
extern unsigned char simEffectLinkTable[] __asm__("simEffectLinkTable");
}  // namespace nfs::copy::raw

namespace nfs::sim {

using RigidBodyTypeName = char[12];

struct SimEffectLinkTable {
    NfsCodePtr deleteStorage;
    NfsCodePtr publish;
};
static_assert(sizeof(SimEffectLinkTable) == 8);
static_assert(offsetof(SimEffectLinkTable, publish) == 4);

inline constexpr copy::Location<copy::raw::rigidBodyTypeName, 0, 0x008aaa10u>
    kRigidBodyTypeName{};
inline constexpr copy::Location<copy::raw::simEffectLinkTable, 0, 0x008ab398u>
    kSimEffectLinkTable{};

}  // namespace nfs::sim
