#pragma once

namespace nfs::world {

class WorldPropRestoration {
public:
    // Restore the registered participants, then forward the native final tail.
    static void RestoreAll();

private:
    static void RestoreBeforeFinalCallback();
};

}  // namespace nfs::world
