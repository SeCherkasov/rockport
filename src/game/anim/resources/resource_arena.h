#pragma once

namespace nfs::anim {
// Registers resources in the animation arena and its intrusive resource list.
class AnimationResourceArena {
public:
    static void Register(void* description);

private:
    struct Registration;
};
}  // namespace nfs::anim
