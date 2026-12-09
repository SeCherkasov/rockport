#pragma once

#include "core/original.h"
#include "game/runtime/security_cookie_storage.h"
#include "core/original_data/shared/objects.h"
#include "game/runtime/diagnostics/security_failure_report.h"
#define NFS_CHECK_NATIVE_STACK_COOKIE_SYMBOL "nfs_check_native_stack_cookie"

namespace nfs::runtime {

// Explicitly guarded frames that still need their original buffer layout.
class StackCookie final {
public:
    // Native entry: ECX holds the saved cookie; EAX, ECX and the compare flags survive.
    static void NFS_THISCALL CheckNative(unsigned saved)
        __asm__(NFS_CHECK_NATIVE_STACK_COOKIE_SYMBOL);

    static unsigned Capture() {
        return ::nfs::runtime::ReadSecurityCookie();
    }

    static void Check(unsigned saved) {
        if (saved != Capture()) {
            SecurityFailureReport::ReportOverrun();
        }
    }

    static unsigned PreserveReply(unsigned saved, unsigned reply) {
        // The 7D6CB0 fast path compares ECX and returns without touching EAX.
        return saved == Capture() ? reply : SecurityFailureReport::ReportOverrun();
    }
};

}  // namespace nfs::runtime
