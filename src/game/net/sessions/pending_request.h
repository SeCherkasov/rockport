#pragma once

#include "core/original.h"

namespace nfs::net {

// The caller owns the request storage and any enclosing cache or ring.
class PendingRequest final {
public:
    static void NFS_THISCALL __attribute__((noipa, force_align_arg_pointer))
    ReleasePayload(void* request);
};

}  // namespace nfs::net
