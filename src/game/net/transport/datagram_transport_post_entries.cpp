#include "game/net/transport/datagramtransportprefix.h"
#include "core/hook.h"
#include "core/preserve.h"
namespace nfs::net {
namespace {
int SendTransportRecord(void* transport, void* record) {
    return static_cast<DatagramTransportPrefix*>(transport)->SendRecord(record);
}
void ReceiveTransportControl(void* transport, void* record, void* peer) {
    static_cast<DatagramTransportPrefix*>(transport)->ReceiveControl(record, peer);
}
}
NFS_TAKES_ESI_EAX_CDECL __attribute__((naked))
int SendTransportRecord_84fd30(void*, void*) {
    asm volatile("push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "mov %0, %%eax\n\tcall *%%eax\n\t"
        "lea 0x8(%%esp), %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        :: "i"(&SendTransportRecord));
    __builtin_unreachable();
}
NFS_TAKES_EAX_EDI_EBX_CDECL __attribute__((naked))
void ReceiveTransportControl_84fe10(void*, void*, void*) {
    asm volatile("push %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "mov %0, %%eax\n\tcall *%%eax\n\t"
        "lea 0xc(%%esp), %%esp\n\t.cfi_adjust_cfa_offset -12\n\tret"
        :: "i"(&ReceiveTransportControl));
    __builtin_unreachable();
}
void NFS_THISCALL PostTransportOpen_84fea0(DatagramTransportPrefix* transport) {
    transport->PostOpenRequest();
}
void NFS_THISCALL PostTransportRefusal_8504b0(DatagramTransportPrefix* transport) {
    transport->PostRefusal();
}
}  // namespace nfs::net
NFS_BIND_CODE(0x0084fd30, nfs::net::SendTransportRecord_84fd30);
NFS_DIAGNOSTIC_CODE(0x0084fd30, nfs::net::SendTransportRecord_84fd30);
NFS_BIND_CODE(0x0084fe10, nfs::net::ReceiveTransportControl_84fe10);
NFS_DIAGNOSTIC_CODE(0x0084fe10, nfs::net::ReceiveTransportControl_84fe10);
NFS_BIND_CODE(0x0084fea0, nfs::net::PostTransportOpen_84fea0);
NFS_DIAGNOSTIC_CODE(0x0084fea0, nfs::net::PostTransportOpen_84fea0);
NFS_BIND_CODE(0x008504b0, nfs::net::PostTransportRefusal_8504b0);
NFS_DIAGNOSTIC_CODE(0x008504b0, nfs::net::PostTransportRefusal_8504b0);
