#include "game/net/transport/datagramtransportprefix.h"
#include "core/hook.h"
#include "core/preserve.h"
namespace nfs::net {
namespace {
void FlushSendWindow(void* owner) {
    static_cast<DatagramTransportPrefix*>(owner)->FlushSendWindow();
}
}
NFS_TAKES_EBX_CDECL __attribute__((naked)) void FlushTransportSendWindow_84fef0() {
    asm volatile("push %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "mov %0, %%eax\n\tcall *%%eax\n\t"
        "lea 0x4(%%esp), %%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: "i"(&FlushSendWindow));
    __builtin_unreachable();
}
void NFS_THISCALL RetryTransportSendWindow_850500(DatagramTransportPrefix* owner) {
    owner->RetrySendWindow();
}
}  // namespace nfs::net
NFS_BIND_CODE(0x0084fef0, nfs::net::FlushTransportSendWindow_84fef0);
NFS_DIAGNOSTIC_CODE(0x0084fef0, nfs::net::FlushTransportSendWindow_84fef0);
NFS_BIND_CODE(0x00850500, nfs::net::RetryTransportSendWindow_850500);
NFS_DIAGNOSTIC_CODE(0x00850500, nfs::net::RetryTransportSendWindow_850500);
