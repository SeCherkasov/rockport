#pragma once

namespace nfs::race { struct RacerInfo; }

namespace nfs::lua {
// Captures and restores the start placement stored by each current racer.
class RaceStartPositions final {
public:
    static void Capture();
    static void Restore();

private:
    static void ResetPlacementController();
    static void RestoreRacer(race::RacerInfo* racer);
};
} // namespace nfs::lua
