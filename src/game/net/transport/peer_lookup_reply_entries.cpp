#include "game/net/transport/peer_lookup_replies.h"
#include "core/hook.h"
#include "core/preserve.h"

namespace nfs::net {
NFS_TAKES_EDI_CDECL int __attribute__((naked, noipa)) ParsePeerReplyEntry_863d90() {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        :: "i"(&PeerLookupReplies::ParseIncoming) : "memory");
}
int __attribute__((naked, noipa)) ReportPeerTargetsEntry_864210() {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: "i"(&PeerLookupReplies::ReportIncoming) : "memory");
}
NFS_TAKES_ESI_EDI_CDECL int __attribute__((naked, noipa)) ParsePeerTargetEntry_863e80() {
    asm volatile("pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\tpushl %%esi\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P0\n\taddl $8,%%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\tret"
        :: "i"(&PeerLookupReplies::ParseTarget) : "memory");
}
NFS_TAKES_EBX_ESI_CDECL int __attribute__((naked, noipa)) BindPeerTargetEntry_864040() {
    asm volatile("pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\tpushl %%esi\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P0\n\taddl $8,%%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\tret"
        :: "i"(&PeerLookupReplies::BindTarget) : "memory");
}
NFS_TAKES_ECX_ESI_CDECL void __attribute__((naked, noipa)) SendPeerSourceReportEntry_864140() {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\tpushl %%ecx\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P0\n\taddl $12,%%esp\n\t"
        ".cfi_adjust_cfa_offset -12\n\tret"
        :: "i"(&PeerLookupReplies::SendReportIncoming) : "memory");
}
}  // namespace nfs::net
NFS_BIND_CODE(0x00863d90, nfs::net::ParsePeerReplyEntry_863d90);
NFS_DIAGNOSTIC_CODE(0x00863d90, nfs::net::ParsePeerReplyEntry_863d90);
NFS_BIND_CODE(0x00864210, nfs::net::ReportPeerTargetsEntry_864210);
NFS_DIAGNOSTIC_CODE(0x00864210, nfs::net::ReportPeerTargetsEntry_864210);
NFS_BIND_CODE(0x00863e80, nfs::net::ParsePeerTargetEntry_863e80);
NFS_DIAGNOSTIC_CODE(0x00863e80, nfs::net::ParsePeerTargetEntry_863e80);
NFS_BIND_CODE(0x00864040, nfs::net::BindPeerTargetEntry_864040);
NFS_DIAGNOSTIC_CODE(0x00864040, nfs::net::BindPeerTargetEntry_864040);
NFS_BIND_CODE(0x00864140, nfs::net::SendPeerSourceReportEntry_864140);
NFS_DIAGNOSTIC_CODE(0x00864140, nfs::net::SendPeerSourceReportEntry_864140);
