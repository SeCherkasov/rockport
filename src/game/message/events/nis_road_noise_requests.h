#pragma once

#include "core/original.h"

namespace nfs::message {

// Queued NIS road-noise requests also publish the held control word.
class NISRoadNoiseRequests {
public:
    static void* NFS_THISCALL Publish(void* storage, unsigned first);
    static void Record(void* message)
        __attribute__((force_align_arg_pointer));
    static int RecordFromScript(void* state)
        __attribute__((force_align_arg_pointer));
};

}  // namespace nfs::message
