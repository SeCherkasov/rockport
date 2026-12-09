#pragma once

#include "core/original.h"

namespace nfs::anim {

// Per-channel tables and the two decoded-frame buffers of Class_008957C8.
// The existing track owns their lifetime; initialization retains its callback
// publication order and does not add destruction or allocation-failure policy.
class ScalarDeltaTrackTables {
public:
    static void NFS_THISCALL InitializeBuffers(void* self);
};

}  // namespace nfs::anim
