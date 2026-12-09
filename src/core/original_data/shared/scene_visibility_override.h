#pragma once

#include <cstddef>

namespace nfs {

// The NIS lifecycle and the world overlay lifecycle both contribute credits.
struct SceneVisibilityOverrideStorage {
    unsigned count;
    unsigned char reserved[4];
};

static_assert(sizeof(SceneVisibilityOverrideStorage) == 8);
static_assert(offsetof(SceneVisibilityOverrideStorage, count) == 0);
static_assert(offsetof(SceneVisibilityOverrideStorage, reserved) == 4);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern SceneVisibilityOverrideStorage sceneVisibilityOverrides __asm__("sceneVisibilityOverrides");
#endif

inline unsigned& SceneVisibilityOverrideCount() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return sceneVisibilityOverrides.count;
#else
    return *reinterpret_cast<unsigned*>(0x009a3a70u);
#endif
}

inline volatile unsigned& SceneVisibilityOverrideCountVolatile() {
    return SceneVisibilityOverrideCount();
}

}  // namespace nfs
