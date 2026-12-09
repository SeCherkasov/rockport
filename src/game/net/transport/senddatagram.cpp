#include "game/net/voice/voice_datagram_endpoint.h"
#include "platform/imports.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "game/net/voice/voice_packet_protocol.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {

struct __attribute__((may_alias)) VoiceDatagramEndpoint::SendArguments {
    VoiceEndpointState* volatile endpoint;
    const VoicePacketPeer* volatile peer;
    const void* volatile payload;
    volatile int length;
};

namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
using Word = unsigned __attribute__((may_alias));
using Half = unsigned short __attribute__((may_alias));
using SendToFn = int NFS_STDCALL(int, const void*, int, int, const void*, int);
}

int VoiceDatagramEndpoint::Send(VoiceEndpointState*, const VoicePacketPeer*,
                               const void*, int) {
    // Borrow the caller's physical words, including the late endpoint/payload reads.
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "lea 4(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: [body] "i" (&SendIncoming) : "eax", "ecx", "edx", "memory", "cc");
}

int VoiceDatagramEndpoint::SendIncoming(SendArguments& arguments) {
    static_assert(sizeof(SendArguments) == 16);
    static_assert(offsetof(SendArguments, endpoint) == 0);
    static_assert(offsetof(SendArguments, peer) == 4);
    static_assert(offsetof(SendArguments, payload) == 8);
    static_assert(offsetof(SendArguments, length) == 12);
    const unsigned cookie = runtime::StackCookie::Capture();
    const VoicePacketPeer* const peer = arguments.peer;
    const unsigned address = peer->address;
    int reply = 0;
    if (address != 0) {
        VoiceEndpointAddress destination;
        *reinterpret_cast<volatile Word*>(&destination) = 0;
        destination.address = 0;
        destination.address = address;
        const unsigned short port =
            *reinterpret_cast<const volatile Half*>(&peer->port);
        destination.reserved[0] = 0;
        VoiceEndpointState* const endpoint = arguments.endpoint;
        destination.reserved[1] = 0;
        const int length = arguments.length;
        const int socket = endpoint->socket;
        destination.port = port;
        const void* const payload = arguments.payload;
        destination.family = 2;
        auto* const sendTo = *reinterpret_cast<SendToFn* volatile*>(NFS_IMPORT_AT(sendto));
        reply = sendTo(socket, payload, length, 0, &destination, 0x10);
    }
    runtime::StackCookie::Check(cookie);
    return reply;
}

} // namespace nfs::net

NFS_BIND_CODE(0x00866b50, nfs::net::VoiceDatagramEndpoint::Send);
NFS_DIAGNOSTIC_CODE(0x00866b50, nfs::net::VoiceDatagramEndpoint::Send);
