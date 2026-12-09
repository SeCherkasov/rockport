#pragma once

#include "core/original.h"
#include "game/net/sessions/onlinesessionprefix.h"
#include "game/net/legacy/reportingprefix.h"

namespace nfs::net {
// One link service protocol: the paired stop/wake events, worker handle and
// service mutex. SessionRuntimePrefix is borrowed, not a complete allocation.
class NetworkLinkRuntime {
public:
    // 0x7A01C0: ordered lobby startup, cdecl0, full 0/-1, RET0.
    static int __attribute__((noipa, force_align_arg_pointer)) StartOnlineServices();
    // 0x79F450: ordered lobby teardown, cdecl0/void, RET0.
    static void __attribute__((noipa, force_align_arg_pointer)) StopLobbyServices();
    // 0x799EB0: native4 thiscall0, AL bool, RET0.
    static bool NFS_THISCALL __attribute__((force_align_arg_pointer)) Start(
        OnlineSessionRuntimePrefix* self);
    // 0x7A0F50: native4 thiscall0, void RET0.
    static void NFS_THISCALL __attribute__((force_align_arg_pointer)) Shutdown(
        OnlineSessionRuntimePrefix* self);
    // 0x7A00F0: cdecl0 void, native four-byte entry, RET0.
    static void __attribute__((force_align_arg_pointer)) ResetOnlineState();
    // The reporting manager is a distinct borrowed prefix, never a session layout.
    // 0x79F590: native4 thiscall3 void, RET12.
    static void NFS_THISCALL __attribute__((force_align_arg_pointer)) StartReporting(
        ReportingRuntimePrefix* self, int count, int second, int third);
    // 0x79E100: native4 thiscall0 void, RET0.
    static void NFS_THISCALL __attribute__((force_align_arg_pointer)) StopReporting(
        ReportingRuntimePrefix* self);
    // 0x7976B0: cdecl0, unread provider context, full int zero, RET0.
    static int __attribute__((noipa, force_align_arg_pointer)) RunWorker();
    // 0x797610: cdecl0, void RET0.
    static void __attribute__((force_align_arg_pointer)) Service();

private:
    static void ClearReportingState();
    static void ReleaseLiveSession();
    static bool CreateWorker(void* context);
    static int __attribute__((noipa, force_align_arg_pointer)) WorkerEntry(unsigned context);
    static void __attribute__((noipa, force_align_arg_pointer)) WakeWorker();
    static void StopWorker();
    static void ReleaseSessionLinks(OnlineSessionRuntimePrefix* session);
    static void DrainPendingChecks();
};
}  // namespace nfs::net
