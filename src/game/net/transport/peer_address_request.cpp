#include "game/net/transport/ipv4_socket_address.h"
#include "game/runtime/security_cookie_storage.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "game/string/formatting/formatter.h"
#include "game/net/transport/peer_address_request.h"
#include "game/net/transport/peer_lookup_state.h"
#include "game/net/http/http_fetch.h"
#include "core/hook.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <cstddef>

namespace nfs::net {

namespace {


struct QueryFrame {
    char path[0x100];
    volatile unsigned cookie;
};
static_assert(offsetof(QueryFrame, cookie) == 0x100);
static_assert(sizeof(QueryFrame) == 0x104);

void FormatQuery(QueryFrame& frame, PeerLookupRecord& lookup) {
    const unsigned address = lookup.address;
    // Native863B35 captures the port before Text, not after its callback.
    const int port = lookup.advertisedPort;
    const char* const addressText = IPv4SocketAddress::FormatHostWord(address);
    ::nfs::str::format::PrintfFormatter::PrintBuffer(frame.path,
        reinterpret_cast<const char*>(NFS_AT(rdata_008C8330)), addressText, port);
}

}  // namespace

int PeerAddressRequest::Start(void* original) {
    QueryFrame frame;
    frame.cookie = ::nfs::runtime::ReadSecurityCookie();
    // Native ESI retains this lookup through both formatting callbacks.
    asm volatile("" : "+r"(original) :: "memory");
    auto& lookup = *static_cast<PeerLookupRecord*>(original);
    FormatQuery(frame, lookup);
    const int serverPort = lookup.serverPort;
    const int answer = HttpFetch::Get(&lookup.transfer, lookup.host, serverPort,
        frame.path, lookup.session);
    const unsigned cookie = frame.cookie;
    lookup.state = 1;
    ::nfs::runtime::StackCookie::CheckNative(cookie);
    return answer;
}

// Native ESI=lookup, no stack arguments, full transport reply in EAX.
int __attribute__((naked, noipa)) RequestPeerEntry_863b20() {
    asm volatile("pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\taddl $4,%%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\tret"
        :: "i"(&PeerAddressRequest::Start) : "memory");
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00863b20, nfs::net::RequestPeerEntry_863b20);
NFS_DIAGNOSTIC_CODE(0x00863b20, nfs::net::RequestPeerEntry_863b20);
