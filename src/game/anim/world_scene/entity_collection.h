#pragma once

#include "game/anim/world_scene/entity_tree.h"

namespace nfs::anim {
struct EntityCollectionEntries;

// Borrowed collection prefix only; this does not describe an allocation extent.
struct __attribute__((may_alias)) AnimationEntityCollection {
    unsigned char unknown00[0x14];
    WorldSceneLink entities;

    void* FindByFlags(unsigned flags);
    void* FindByModelName(const char* name);
    long double LongestPlaybackDuration();

private:
    friend struct EntityCollectionEntries;
    void* FindByFlagsArgument(const volatile unsigned& flags);
};
static_assert(offsetof(AnimationEntityCollection, entities) == 0x14);
}  // namespace nfs::anim
