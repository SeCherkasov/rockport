#pragma once

#include <cstddef>
#include <cstdint>

#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
#include "core/original.h"
#endif

namespace nfs::anim {

inline constexpr unsigned kSceneActorNameCount = 16;
using SceneActorNameArray = char[kSceneActorNameCount][16];
struct SceneActorNameStorage {
    SceneActorNameArray names;
    std::uint32_t trailingWords[8];
};
static_assert(sizeof(SceneActorNameArray) == 0x100);
static_assert(offsetof(SceneActorNameStorage, trailingWords) == 0x100);
static_assert(sizeof(SceneActorNameStorage) == 0x120);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern const SceneActorNameStorage sceneActorNameStorage;
#endif

inline const SceneActorNameArray& SceneActorNames() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return sceneActorNameStorage.names;
#else
    return *reinterpret_cast<const SceneActorNameArray*>(NFS_DATA(0x008EC318u));
#endif
}

}  // namespace nfs::anim
