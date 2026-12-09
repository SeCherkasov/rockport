#pragma once

#include "core/original.h"

namespace nfs::net {

class SessionRecordLookup final {
public:
    // The holder is borrowed. A missing link, a stopped service, or a missing
    // record all give a null result.
    static void* NFS_THISCALL FindByKey(void* holder, const void* key)
        __attribute__((naked, noipa));

private:
    static void* FindBorrowed(void* holder, const void* const volatile* key)
        __attribute__((noipa, force_align_arg_pointer));
};

}  // namespace nfs::net
