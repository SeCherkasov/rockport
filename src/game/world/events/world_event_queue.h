#pragma once

namespace nfs::world {
// Owns the event/listener pools and one delivery pass over the pending queue.
// Events posted by listeners are delivered on the next pass, after retained events.
class WorldEventQueue {
public:
    static void InitializePools();
    static void ShutdownPools();
    static void DispatchPending();
};
}  // namespace nfs::world
