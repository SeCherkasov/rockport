#pragma once

#include <cstdint>
#include "game/containers/linked_list.h"

namespace nfs::stl {
// Compatibility names for existing embedded hook declarations.
using ListLinkPrefix = containers::RingLinks;
using ListValueNode = containers::RingValueNode;
}  // namespace nfs::stl
