#pragma once

namespace nfs::world {
// Owns the boundary-marker model used while visible zones are open. Scenery
// records and the shared model pool remain owned by their existing services.
class VisibleZoneMarker {
public:
    static void Initialize();
    static void Shutdown();
};
} // namespace nfs::world
