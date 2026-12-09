#include "game/net/transport/datagramtransportprefix.h"
#include "core/hook.h"
#include "core/preserve.h"
namespace nfs::net {
namespace {
void AcknowledgeWindow(void* owner, void* record) {
    static_cast<DatagramTransportPrefix*>(owner)->AcknowledgeSendWindow(record);
}
int ReceiveRecord(void* owner, void* const volatile* record_cell) {
    return static_cast<DatagramTransportPrefix*>(owner)->ReceiveRecord(*record_cell);
}
}
NFS_TAKES_EAX_ECX_CDECL __attribute__((naked)) void AcknowledgeTransportWindow_850270() {
    asm volatile("push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "mov %0, %%eax\n\tcall *%%eax\n\t"
        "lea 0x8(%%esp), %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        :: "i"(&AcknowledgeWindow));
    __builtin_unreachable();
}
NFS_TAKES_EBX_CDECL __attribute__((naked)) int ReceiveTransportRecord_850310(void*, void*) {
    asm volatile("lea 0x4(%%esp), %%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "mov %0, %%eax\n\tcall *%%eax\n\t"
        "lea 0x8(%%esp), %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        :: "i"(&ReceiveRecord));
    __builtin_unreachable();
}
}  // namespace nfs::net
NFS_BIND_CODE(0x00850270, nfs::net::AcknowledgeTransportWindow_850270);
NFS_DIAGNOSTIC_CODE(0x00850270, nfs::net::AcknowledgeTransportWindow_850270);
NFS_BIND_CODE(0x00850310, nfs::net::ReceiveTransportRecord_850310);
NFS_DIAGNOSTIC_CODE(0x00850310, nfs::net::ReceiveTransportRecord_850310);
