#pragma once
#if defined(__x86_64__)
#include "game/lua/bindings/native_trigger_placement.h"
#else

namespace nfs::lua {
// Trigger-driven streaming and two-racer placement on neighbouring road lanes.
class ScriptTriggerPlacement final {
public:
    static void WarpPlayer(void* trigger);
    static void PlaceOnLanes();

private:
    struct LanePlacement;
    static void PlaceRacers(void* context);
    static void ReleaseProbe(void* context);
    static void AimProbe(LanePlacement& placement);
    static unsigned CountLanes(LanePlacement& placement, int direction);
    static void PlaceRacer(LanePlacement& placement, unsigned index);
};
} // namespace nfs::lua

#endif
