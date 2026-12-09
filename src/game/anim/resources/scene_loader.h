#pragma once

namespace nfs::anim {
// Loads the two selected resource bands into the animation arena.
class AnimationSceneLoader {
public:
    static int SizeNeeded();

    // The native inactive entry clears AL while retaining incoming EAX[31:8].
    static unsigned NextStep();
    static unsigned NextStepWithSeed(unsigned incomingEax);
    static void ResourceLoaded(unsigned context);

private:
    static unsigned NextActiveStep();
};
}  // namespace nfs::anim
