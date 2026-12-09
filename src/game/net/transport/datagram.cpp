#include "core/hook.h"
#include "game/net/voice/voice_datagram_endpoint.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/net/voice/voice_packet_tags.h"

// A fixed four-byte datagram to a peer, the endpoint and peer handed in
// registers, through VoiceDatagramEndpoint::Send.

namespace nfs::net {
namespace {

// 0x00864DB0, 18 bytes. Sends the four bytes at 0x0090D4FC to the peer in
// eax through the endpoint in ecx (0x00866B50). Both registers are read
// before any write; nothing on the stack, cdecl, bare `ret`. No call site
// or reference remains in the image; keep its full send reply in EAX anyway.
int SendWordBody_864db0(const void* peer, void* endpoint) {
    return VoiceDatagramEndpoint::Send(static_cast<VoiceEndpointState*>(endpoint),
        static_cast<const VoicePacketPeer*>(peer),
        &PacketTags().disconnect, sizeof(PacketTags().disconnect));
}

}  // namespace

NFS_TAKE_EAX_ECX_CDECL_R(0, int, SendWord_864db0,
                         ([[maybe_unused]] const void* peer,
                          [[maybe_unused]] void* endpoint),
                         SendWordBody_864db0)

}  // namespace nfs::net

NFS_BIND_CODE(0x00864db0, nfs::net::SendWord_864db0);
NFS_DIAGNOSTIC_CODE(0x00864db0, nfs::net::SendWord_864db0);
