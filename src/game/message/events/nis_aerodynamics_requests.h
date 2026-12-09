#pragma once

#include "core/original.h"

namespace nfs::message {

// NIS aerodynamic requests carry the value published to the shared control.
class NISAerodynamicsRequests {
public:
    static void* NFS_THISCALL PublishBits(void* storage, unsigned value);
    static void Record(void* message)
        __attribute__((force_align_arg_pointer));
    static int RecordFromScript(void* message)
        __attribute__((force_align_arg_pointer));
};

}  // namespace nfs::message
