#include "game/net/voice/voice_datagram_endpoint.h"
#include "core/hook.h"

namespace nfs::net {
// Preserve the original port cell across allocation and the socket callback.
__attribute__((naked, noipa)) VoiceEndpointState* VoiceDatagramEndpoint::Open(int) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&OpenIncoming) : "memory");
}
} // namespace nfs::net

NFS_BIND_CODE(0x00866a80, nfs::net::VoiceDatagramEndpoint::Open);
NFS_DIAGNOSTIC_CODE(0x00866a80, nfs::net::VoiceDatagramEndpoint::Open);
NFS_BIND_CODE(0x00866b30, nfs::net::VoiceDatagramEndpoint::Close);
NFS_DIAGNOSTIC_CODE(0x00866b30, nfs::net::VoiceDatagramEndpoint::Close);
