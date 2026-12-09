#pragma once

#include "core/original.h"
#include "game/net/legacy/reportingprefix.h"

namespace nfs::net {
// Synchronize the borrowed reporting manager's peers with a room roster.
// This controller adds no physical fields, allocation extent or ownership.
class ReportingRoster final {
public:
    // 0x007989E0: native4 thiscall1 void, RET4.
    static void NFS_THISCALL __attribute__((force_align_arg_pointer)) Reconcile(
        ReportingRuntimePrefix* self, void* room);
};
}  // namespace nfs::net
