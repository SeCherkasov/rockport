#include "game/net/transport/datagramtransportprefix.h"
#include "core/hook.h"
#include "core/preserve.h"

namespace nfs::net {
int NFS_THISCALL ShutdownTransport_84fda0(DatagramTransportPrefix* transport) {
    return transport->Shutdown();
}
int ResetTransport_851020(DatagramTransportPrefix* transport) {
    return transport->Reset();
}
void DestroyTransport_850de0(DatagramTransportPrefix* transport) {
    transport->Destroy();
}
namespace {
void UnlinkTransport(void* transport) {
    static_cast<DatagramTransportPrefix*>(transport)->Unlink();
}
}
NFS_TAKES_ESI_CDECL __attribute__((naked)) void UnlinkTransport_850d90() {
    asm volatile("push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "mov %0, %%eax\n\tcall *%%eax\n\t"
        "lea 0x4(%%esp), %%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: "i"(&UnlinkTransport));
    __builtin_unreachable();
}
}  // namespace nfs::net
NFS_BIND_CODE(0x0084fda0, nfs::net::ShutdownTransport_84fda0);
NFS_DIAGNOSTIC_CODE(0x0084fda0, nfs::net::ShutdownTransport_84fda0);
NFS_BIND_CODE(0x00851020, nfs::net::ResetTransport_851020);
NFS_DIAGNOSTIC_CODE(0x00851020, nfs::net::ResetTransport_851020);
NFS_BIND_CODE(0x00851100, nfs::net::ResetTransport_851020);
NFS_DIAGNOSTIC_CODE(0x00851100, nfs::net::ResetTransport_851020);
NFS_BIND_CODE(0x00850d90, nfs::net::UnlinkTransport_850d90);
NFS_DIAGNOSTIC_CODE(0x00850d90, nfs::net::UnlinkTransport_850d90);
NFS_BIND_CODE(0x00850de0, nfs::net::DestroyTransport_850de0);
NFS_DIAGNOSTIC_CODE(0x00850de0, nfs::net::DestroyTransport_850de0);
