#pragma once

#include "game/frontend/packages/fepackage.h"

namespace nfs::frontend {
// The actual two incoming words, borrowed for callback-sensitive late reads.
struct __attribute__((may_alias)) PackageObjectPacket {
    FEObject* volatile object;
    volatile int elapsed;
};
static_assert(offsetof(PackageObjectPacket, elapsed) == 4);
static_assert(sizeof(PackageObjectPacket) == 8);
}  // namespace nfs::frontend
