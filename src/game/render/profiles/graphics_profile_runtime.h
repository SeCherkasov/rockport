#pragma once

#include "core/config.h"

namespace nfs::platform::render::native { enum class ProfilePreparation : unsigned; }

namespace nfs::render::profiles {

// Closed-frame producer preparation. This never pumps the file service; a
// pending TPK advances through the game's ordinary ResourceLoading::Service.
platform::render::native::ProfilePreparation PrepareGraphicsProfileRuntime(
    void* nativeDevice, GraphicsProfile profile);

// Register the one profile transaction before BeginFrame and apply a deferred
// Xbox render failure. False means no frame may begin on this boundary.
bool PrepareGraphicsProfileFrame(void* nativeDevice);

// May be called inside an open Xbox frame. Only schedules a PC rollback;
// shader banks, texture overlay and persistent bindings are not changed here.
void FailGraphicsProfileRuntime(void* nativeDevice, const char* reason);

}  // namespace nfs::render::profiles
