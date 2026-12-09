#pragma once
#include "game/world/collision/world_queries.h"
namespace nfs::car {
struct SuspensionWheel;
// Runtime attribute ownership stays with the surface source. Binding is called
// after every probe, including a miss, with the scene's fallback surface.
struct WheelSurfaceSource {
    virtual ~WheelSurfaceSource() = default;
    virtual void BindSurface(SuspensionWheel&, const void* surface) = 0;
};
struct WheelContactEnvironment {
    const world::WorldQueryScene* scene;
    WheelSurfaceSource* surfaces;
    const void* surface;
};
} // namespace nfs::car
