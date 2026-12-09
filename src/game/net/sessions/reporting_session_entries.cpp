#include "game/net/sessions/reporting_sessions.h"
#include "core/hook.h"
namespace nfs::net {
int __attribute__((naked, noipa)) StartReportingSessionEntry_85d210() {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: "i"(&ReportingSessions::StartIncoming) : "memory");
}
void __attribute__((naked, noipa)) OpenReportingPeerEntry_85c770() {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\taddl $16,%%esp\n\t.cfi_adjust_cfa_offset -16\n\tret"
        :: "i"(&ReportingSessions::OpenIncoming) : "memory");
}
}  // namespace nfs::net
NFS_BIND_CODE(0x0085d210, nfs::net::StartReportingSessionEntry_85d210);
NFS_DIAGNOSTIC_CODE(0x0085d210, nfs::net::StartReportingSessionEntry_85d210);
NFS_BIND_CODE(0x0085d320, nfs::net::ReportingSessions::Destroy);
NFS_DIAGNOSTIC_CODE(0x0085d320, nfs::net::ReportingSessions::Destroy);
NFS_BIND_CODE(0x0085c770, nfs::net::OpenReportingPeerEntry_85c770);
NFS_DIAGNOSTIC_CODE(0x0085c770, nfs::net::OpenReportingPeerEntry_85c770);
