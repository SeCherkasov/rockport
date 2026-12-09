#pragma once
#include "game/anim/skeleton/skeleton_pose.h"

namespace nfs::anim {
struct NativePoseSource {
    SkeletonPoseView* volatile skeleton;
};
struct NativePoseChannel {
    void* owner;
    void (*sample)(void*, unsigned timeWord, void* samples, const unsigned* selection);
};
struct ControllerPoseEnvironment {
    const volatile unsigned& frameStamp;
    const volatile unsigned& firstEnabled;
    const volatile unsigned& secondEnabled;
    const volatile unsigned& baseEnabled;
};
}  // namespace nfs::anim
