#pragma once
#include "game/anim/skeleton/skeleton_pose.h"

namespace nfs::anim {
struct NativePoseNode {
    void* owner;
    unsigned char (*evaluate)(void*, float, void*, unsigned*);
    void (*sample)(void*, float, float, void*);
};
// Native owner of the crossfade's numeric state and borrowed pose buffers.
struct PoseCrossfade {
    SkeletonPoseView* volatile skeleton;
    void* volatile firstPose;
    void* volatile secondPose;
    NativePoseNode* volatile first;
    NativePoseNode* volatile second;
    volatile float firstOffset;
    volatile float secondOffset;
    volatile int root;
    float transform[16];
    volatile float fadeStart;
    volatile float fadeSpan;
    volatile float fadeEnd;
    volatile unsigned char seedFirst;
    volatile unsigned char seedSecond;
};
bool EvaluatePoseCrossfade(PoseCrossfade&, float time, void* pose, unsigned* mask);
void SamplePoseCrossfade(PoseCrossfade&, float from, float to, void* pose);
}  // namespace nfs::anim
