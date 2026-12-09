#pragma once

#if defined(__i386__)
#include "core/original.h"
#define NFS_ANIM_THISCALL __attribute__((thiscall))
#else
#define NFS_ANIM_THISCALL
#endif

namespace nfs::anim {

using PoseMatrixComposer = void*(void*, const void*, const void*);

// Borrowed skeleton records retain their 0x70-byte binary format. Pointers
// and mutable provider bindings are native objects, separate from that format.
struct SkeletonPoseView {
    const volatile int& count;
    const unsigned char* records;
    const unsigned* const volatile& sideArray;
    PoseMatrixComposer* const volatile& compose;
};

// The animation skeleton payload is distinct from CAnimSkeleton's loader
// record. Only the count, parent and bind-matrix traversal are established here;
// this view neither owns nor specifies the allocation of the payload.
class SkeletonPose {
   public:
    static void GetStillPoseView(const SkeletonPoseView&, void* destination,
                                 const unsigned* selection);
    static void PoseKeyedView(const SkeletonPoseView&, const void* records,
                              void* matrices, const unsigned* selection);
    static void ComposeTransposedView(const SkeletonPoseView&,
                                      const unsigned char* sources,
                                      unsigned char* destination,
                                      const unsigned* selection);
    // Native49FF90: ECX payload is preserved, two words, RET8.
    // Rows retain their fixed stride when selection rejects a bone.
    static void NFS_ANIM_THISCALL GetStillPose(void* skeleton, void* destination,
                                               const unsigned* selection);

    // Native compatibility boundary: ECX payload, three original words.
    static unsigned NFS_ANIM_THISCALL ComposeTransposed(void* skeleton,
                                                        unsigned char* sources,
                                                        unsigned char* destination,
                                                        const unsigned* selection);

    // Keyed records have stride 0x30; matrices stride 0x40. These ordinary
    // arguments own their frame. Native callers use the original TC3 homes.
    static unsigned PoseKeyed(void* skeleton, const void* records, void* matrices,
                              const unsigned* selection);
    static unsigned NFS_ANIM_THISCALL PoseKeyedEntry(void* skeleton, const void* records,
                                                     void* matrices,
                                                     const unsigned* selection);

    // Two-sided planar rotation composition for sampled skeleton poses.
    static void ComposeRotation(float* output, const float* left, const float* right,
                                const float* sample);
    // Physical ECX/ESI/EAX/EDX compatibility entry, no stack words.
    static void ComposeRotationRegisters();

   private:
    struct KeyedFrame;
    static unsigned RunKeyed(void* skeleton, KeyedFrame* actualFrame,
                             unsigned entrySelection, unsigned count);
    struct RotationScratch;
    static void ComposeRotationFrame(float* output, const float* left, const float* right,
                                     const float* sample, RotationScratch* actualScratch);
    struct CompositionFrame;
    static unsigned Run(void* skeleton, CompositionFrame* actualFrame,
                        unsigned entrySelection);
};

}  // namespace nfs::anim
