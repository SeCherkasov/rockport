#pragma once

#include "core/original.h"

namespace nfs::frontend {
struct OnlineMenuFactory {
    // Keep the incoming cell live across the allocator callback.
    static void* Create(void* const& setup);
};
}  // namespace nfs::frontend
