#pragma once

#include "core/original.h"

namespace nfs::message {

// Queued NIS visual requests share immediate publication.
class NISVisualRequests {
public:
    static void NFS_THISCALL PublishCopLights(void* storage, unsigned first,
        unsigned second, unsigned third, unsigned fourth, unsigned fifth);
    static void NFS_THISCALL PublishPixelate(void* storage, unsigned first,
        unsigned second, unsigned third);

    static void RecordCopLights(void* message)
        __attribute__((force_align_arg_pointer));
    static void RecordPixelate(void* message)
        __attribute__((force_align_arg_pointer));
    static void* NFS_THISCALL PublishMotionBlur(void* storage, unsigned first);
    static void RecordMotionBlur(void* message)
        __attribute__((force_align_arg_pointer));
    static int RecordMotionBlurFromScript(void* state)
        __attribute__((force_align_arg_pointer));
};

}  // namespace nfs::message
