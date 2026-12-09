#pragma once

namespace nfs::anim {
// The scene ring's links are at scene+4; its sentinel is the pair itself.
struct __attribute__((may_alias)) AnimSceneRing {
    void* volatile next;
    void* volatile previous;
    void* Drain();
};
static_assert(sizeof(AnimSceneRing) == 8);
}  // namespace nfs::anim
