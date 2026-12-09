#include "game/memory/allocation/heap.h"
#include "platform/imports.h"
#include "game/memory/allocation/network_heap.h"
#include "game/net/voice/voice_datagram_endpoint.h"
#include "game/net/transport/network_word_order.h"
#include "core/original.h"

namespace nfs::net {
struct __attribute__((may_alias)) VoiceDatagramEndpoint::OpenArguments {
    volatile int port;
};
namespace {
using Word = unsigned __attribute__((may_alias));
using SocketFn = int NFS_STDCALL(int, int, int);
using BindFn = int NFS_STDCALL(int, const void*, int);
using IoctlFn = int NFS_STDCALL(int, unsigned, volatile unsigned*);
using CloseFn = int NFS_STDCALL(int);

template<class Fn> Fn* Import(unsigned address) {
    return *reinterpret_cast<Fn* volatile*>(address);
}
void ClearAddress(VoiceEndpointAddress& address) {
    // Native clears the family/port pair with one DWORD before WORD writes.
    *reinterpret_cast<volatile Word*>(&address) = 0;
    address.address = 0;
    address.reserved[0] = 0;
    address.reserved[1] = 0;
}
void ClearEndpoint(VoiceEndpointState& endpoint) {
    endpoint.socket = 0;
    ClearAddress(endpoint.local);
}
} // namespace

VoiceEndpointState* VoiceDatagramEndpoint::OpenIncoming(OpenArguments& arguments) {
    volatile unsigned nonblocking = 1;
    auto* const endpoint = static_cast<VoiceEndpointState*>(::nfs::memory::AllocateNetworkBlock(0x14u));
    if (endpoint == nullptr) return nullptr;

    ClearEndpoint(*endpoint);
    const int created = Import<SocketFn>(NFS_IMPORT_AT(socket))(2, 2, 0x11);
    endpoint->socket = created;
    if (created == -1) {
        ::nfs::memory::HeapFree(endpoint);
        return nullptr;
    }

    // The original incoming word is sampled after both allocation and socket.
    const int port = arguments.port;
    ClearAddress(endpoint->local);
    endpoint->local.family = 2;
    endpoint->local.address = 0;
    const unsigned short networkPort = NetworkWordOrder::Reverse16(static_cast<unsigned short>(port));
    const int socketToBind = endpoint->socket;
    endpoint->local.port = networkPort;
    if (Import<BindFn>(NFS_IMPORT_AT(bind))(socketToBind, &endpoint->local, 0x10) == -1) {
        // Native releases the record without closing the socket on bind failure.
        ::nfs::memory::HeapFree(endpoint);
        return nullptr;
    }

    const int socketToConfigure = endpoint->socket;
    Import<IoctlFn>(NFS_IMPORT_AT(ioctlsocket))(socketToConfigure, 0x8004667eu, &nonblocking);
    return endpoint;
}

void VoiceDatagramEndpoint::Close(VoiceEndpointState* endpoint) {
    const int socket = endpoint->socket;
    Import<CloseFn>(NFS_IMPORT_AT(closesocket))(socket);
    ::nfs::memory::HeapFree(endpoint);
}
} // namespace nfs::net
