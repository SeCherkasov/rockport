#pragma once

#include "core/original.h"
#include "game/message/events/arena.h"
#include <cstddef>

namespace nfs::message {

// Proven prefix only. The constructor publishes bytes=16, while the two
// LocalPlayer producers request12; this view does not infer allocation size.
struct EPursuitBreaker {
    QueuedEvent event;
    unsigned on;

    static EPursuitBreaker* NFS_THISCALL Construct(EPursuitBreaker* self, unsigned on);
    static void NFS_THISCALL Release(EPursuitBreaker* self);
    static EPursuitBreaker* NFS_THISCALL Delete(EPursuitBreaker* self, unsigned flags);
    static void Make(const unsigned* argument);
    static unsigned Name();
};
static_assert(offsetof(EPursuitBreaker, event) == 0);
static_assert(offsetof(EPursuitBreaker, on) == 8);

} // namespace nfs::message
