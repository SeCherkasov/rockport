#pragma once

#include <cstddef>
#include "game/frontend/packages/fepackage.h"

namespace nfs::frontend {
// The native hot-spot operation reuses its actual third and fourth words.
struct __attribute__((may_alias)) PackagePointerPacket {
    FEPackage* volatile package;
    PackageMouseState* volatile state;
    volatile float across;
    volatile float down;
};
static_assert(sizeof(PackagePointerPacket) == 0x10);
static_assert(offsetof(PackagePointerPacket, across) == 8);
static_assert(offsetof(PackagePointerPacket, down) == 0xc);
}  // namespace nfs::frontend
