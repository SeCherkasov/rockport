#if defined(__i386__)
#pragma once
#include "core/original.h"
#include <cstddef>

namespace nfs::anim {
// Borrowed cyclic-controller prefix witnessed by whole4AA420 and the facing
// chain4A7CA0/4A7D50/4A9AF0. No allocation
// size, constructor, lifetime or relationship to other interfaces is inferred.
struct __attribute__((may_alias)) CyclicPosePair {
    unsigned char unknown00[0x10];
    void* volatile firstTrack;
    void* volatile secondTrack;
    volatile unsigned blendWeight; // Same float word is compared and forwarded.
    unsigned char unknown1c[8];
    void* volatile skeleton;
    volatile float firstPhaseScale;
    volatile float secondPhaseScale;
    volatile float firstPhaseOffset;
    volatile float secondPhaseOffset;
    volatile float frequency;
    volatile unsigned inputTime;
    volatile float localTimeOffset;
    union { unsigned char unknown44[4]; volatile unsigned facingSpan; };
    union { float rootRotation[4]; volatile unsigned facingRotation[4]; };
    volatile unsigned char facingInitialized;

    // Physical slot6: all three public words, RET12, complete EAX transport.
    static unsigned NFS_THISCALL Sample(CyclicPosePair*, unsigned time,
                                        void* pose, unsigned unused);
    static unsigned Run(CyclicPosePair*, volatile unsigned* originalArguments);

    // The two samplers consume the accumulated root turn and ignore the
    // trace formatter residue. These operations have a void contract.
    void StartFacing(float*) __attribute__((noipa));
    void EndFacing(float*) __attribute__((noipa));
    void StepFacing(unsigned span) __attribute__((noipa));
    static void NFS_THISCALL StartFacingEntry(CyclicPosePair*, float*)
        __attribute__((naked, noipa));
    static void NFS_THISCALL EndFacingEntry(CyclicPosePair*, float*)
        __attribute__((naked, noipa));
    static void NFS_THISCALL StepFacingEntry(CyclicPosePair*, unsigned)
        __attribute__((naked, noipa));
private:
    static void FacingIncoming(CyclicPosePair*, volatile unsigned* frame,
                               volatile unsigned* outputHome, unsigned atEnd)
        __attribute__((noipa, force_align_arg_pointer));
    static void StepFacingIncoming(CyclicPosePair*, volatile unsigned* frame,
                                   volatile unsigned* spanHome, unsigned initialized)
        __attribute__((noipa, force_align_arg_pointer));
};
static_assert(offsetof(CyclicPosePair, firstTrack) == 0x10);
static_assert(offsetof(CyclicPosePair, secondTrack) == 0x14);
static_assert(offsetof(CyclicPosePair, blendWeight) == 0x18);
static_assert(offsetof(CyclicPosePair, skeleton) == 0x24);
static_assert(offsetof(CyclicPosePair, firstPhaseScale) == 0x28);
static_assert(offsetof(CyclicPosePair, secondPhaseScale) == 0x2c);
static_assert(offsetof(CyclicPosePair, firstPhaseOffset) == 0x30);
static_assert(offsetof(CyclicPosePair, secondPhaseOffset) == 0x34);
static_assert(offsetof(CyclicPosePair, frequency) == 0x38);
static_assert(offsetof(CyclicPosePair, inputTime) == 0x3c);
static_assert(offsetof(CyclicPosePair, localTimeOffset) == 0x40);
static_assert(offsetof(CyclicPosePair, rootRotation) == 0x48);
static_assert(offsetof(CyclicPosePair, facingSpan) == 0x44);
static_assert(offsetof(CyclicPosePair, facingRotation) == 0x48);
static_assert(offsetof(CyclicPosePair, facingInitialized) == 0x58);
} // namespace nfs::anim

#else
#include "game/anim/blending/span_cursor.h"
#include "game/anim/skeleton/skeleton_pose.h"
namespace nfs::anim {
struct NativeCyclicTrack {
    void* owner;
    unsigned (*sample)(void*, unsigned phaseWord, void*, const unsigned*);
    void (*rotation)(void*, unsigned firstPhase, unsigned secondPhase, float*);
    unsigned short (*keyCount)(void*, unsigned second);
};
struct CyclicPosePair {
    SpanCursor& cursor;
    SkeletonPoseView* volatile skeleton;
    void* volatile secondScratch;
    volatile unsigned facingSpan;
    float rootRotation[4];
    volatile unsigned char facingInitialized;
    volatile unsigned& facingTraceCounter;
    unsigned Sample(unsigned timeWord, void* pose);
    bool SamplePhases(float first, float second, void* pose);
    unsigned SamplePhasePacket(float first, const volatile unsigned& second, void* pose);
    void TurnRoot(void* pose);
    void StartFacing(float*);
    void EndFacing(float*);
    void StepFacing(unsigned);
};
}  // namespace nfs::anim
#endif
