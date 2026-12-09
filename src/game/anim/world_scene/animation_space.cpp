#include "game/world/spatial/spacenode.h"
#include "game/anim/world_scene/animation_space.h"
#include "core/original.h"

namespace nfs::world {
}

namespace nfs::anim {
namespace {
using RawWord = unsigned __attribute__((may_alias));
}

void AnimationSpace::SetTransform(const math::Matrix4& transform) {
    transform.CopyTo(localTransform);
    if (dirty == 0) ::nfs::world::SpaceNode::MarkSubtreeDirty(reinterpret_cast<::nfs::world::SpaceNode*>(this));
}

void AnimationSpace::SetPosition(const float* position) {
    const long double y = *reinterpret_cast<const volatile float*>(position + 1);
    asm volatile("" :: "t"(y) : "memory");
    const long double z = *reinterpret_cast<const volatile float*>(position + 2);
    asm volatile("" :: "t"(z) : "memory");
    const unsigned xWord = *reinterpret_cast<const volatile RawWord*>(position);
    positionXWord = xWord;
    positionY = static_cast<float>(y);
    positionZ = static_cast<float>(z);
    if (dirty == 0) ::nfs::world::SpaceNode::MarkSubtreeDirty(reinterpret_cast<::nfs::world::SpaceNode*>(this));
}

}  // namespace nfs::anim
