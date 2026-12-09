#pragma once

#include <cstddef>

namespace nfs::anim {

struct SceneLoadProgress {
    unsigned char active;
    unsigned char padding[3];
    unsigned registeredFirstBand;
    unsigned registeredSecondBand;
};

struct SceneResourceArena {
    void* memory;
    unsigned cursor;
    unsigned allocationMode;
};

static_assert(offsetof(SceneLoadProgress, active) == 0);
static_assert(offsetof(SceneLoadProgress, registeredFirstBand) == 4);
static_assert(offsetof(SceneLoadProgress, registeredSecondBand) == 8);
static_assert(sizeof(SceneLoadProgress) == 12);
static_assert(offsetof(SceneResourceArena, memory) == 0);
static_assert(offsetof(SceneResourceArena, cursor) == 4);
static_assert(offsetof(SceneResourceArena, allocationMode) == 8);
static_assert(sizeof(SceneResourceArena) == 12);
static_assert(sizeof(void*) == 4);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern void* sceneChunk37070 __asm__("sceneChunk37070");
extern void* sceneChunk37060 __asm__("sceneChunk37060");
extern SceneLoadProgress sceneLoadProgress __asm__("sceneLoadProgress");
extern SceneResourceArena sceneResourceArena __asm__("sceneResourceArena");
extern unsigned selectedSceneKey __asm__("selectedSceneKey");
extern unsigned selectedSceneBands __asm__("selectedSceneBands");
#endif

inline void*& SceneChunk37070() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return sceneChunk37070;
#else
    return *reinterpret_cast<void**>(0x0090d9d0u);
#endif
}

inline void*& SceneChunk37060() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return sceneChunk37060;
#else
    return *reinterpret_cast<void**>(0x0090d9e4u);
#endif
}

inline SceneLoadProgress& SceneLoading() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return sceneLoadProgress;
#else
    return *reinterpret_cast<SceneLoadProgress*>(0x0090da10u);
#endif
}

inline SceneResourceArena& SceneArena() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return sceneResourceArena;
#else
    return *reinterpret_cast<SceneResourceArena*>(0x0090da1cu);
#endif
}

inline unsigned& SelectedSceneKey() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return selectedSceneKey;
#else
    return *reinterpret_cast<unsigned*>(0x0090db38u);
#endif
}

inline unsigned& SelectedSceneBands() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return selectedSceneBands;
#else
    return *reinterpret_cast<unsigned*>(0x0090db3cu);
#endif
}

inline unsigned ReadSelectedFirstBand() {
    return static_cast<volatile unsigned&>(SelectedSceneBands());
}

inline unsigned ReadSelectedSecondBand() {
    using PackedHalfword = unsigned short __attribute__((may_alias));
    auto* bytes = reinterpret_cast<volatile unsigned char*>(&SelectedSceneBands());
    return *reinterpret_cast<volatile PackedHalfword*>(bytes + 2);
}

}  // namespace nfs::anim
