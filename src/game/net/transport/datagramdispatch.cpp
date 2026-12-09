#include "game/net/voice/voice_packet_protocol.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "game/net/voice/voice_datagram_endpoint.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/net/voice/voice_packet_tags.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sweep50 {
int ReceiveDatagram_866bc0(void* endpoint, void* peer, void* payload, int capacity);;
using ReceiveDatagram_866bc0Fn = int(void* endpoint, void* peer, void* payload, int capacity);;
}  // namespace nfs::sweep50

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep50 {
}  // namespace nfs::sweep50



// Belongs next to net/senddatagram.cpp's VoiceDatagramEndpoint::Send and
// ReceiveDatagram_866bc0: one datagram taken off the endpoint and handed to
// the peer entry it came from, or to the handshake when it opens with the
// tag at 0x0090D4F8.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// A datagram as the two handlers read it: its length less the six-byte
// header, then the bytes as received (0x404 of room).
struct Packet {
    int length;
    unsigned char data[0x404];
};

// 0x00866BC0 ReceiveDatagram_866bc0 (sweep50.cpp), cdecl, four words: the
// sender comes back as two words, address and port.
using Receive865600Fn = int(void* endpoint, unsigned* sender, void* payload,
                            int capacity);
// 0x007D6CB0, the frame cookie check, the cookie in ecx.

bool SameTag(const unsigned char* data, const void* tag) {
    const auto* const want = ::nfs::Opaque(static_cast<const unsigned char*>(tag));
    return data[0] == want[0] && data[1] == want[1] && data[2] == want[2];
}

}  // namespace

// 0x00865600, 321 bytes. The owner is the one
// stack word; cdecl, bare `ret`. Answers the received length (0 at once
// when the owner has no endpoint at +0), after the cookie check.
//
// 0x00865635..0x00865653: receive into the packet's bytes, the sender into
//   two words; nothing more when the length is not positive.
// 0x00865659..0x008656A7: the packet length is the received length less
//   six; look for the entry among the +0x10 entries of 0x45C bytes at +0x14
//   whose words at +8 and +0xC equal the sender.
// 0x008656B4..0x008656CD: a known sender's datagram goes to 0x008652D0.
// 0x008656CF..0x00865723: otherwise one opening with the three bytes at
//   0x0090D4F8 goes to the handshake 0x00865540, one opening with those at
//   0x0090D4FC is left alone, and anything else is answered with the four
//   bytes at 0x0090D4FC.
int Dispatch_865600(void* owner) {
    const unsigned cookie = runtime::StackCookie::Capture();
    void* const endpoint = At<void*>(owner, 0u);
    if (endpoint == nullptr) {
        runtime::StackCookie::Check(cookie);
        return 0;
    }

    unsigned sender[2];
    Packet packet;
    const int received = ::nfs::Named<::nfs::sweep50::ReceiveDatagram_866bc0Fn>(&::nfs::sweep50::ReceiveDatagram_866bc0)(
        endpoint, sender, packet.data, 0x404);
    if (received > 0) {
        const int count = At<int>(owner, 0x10u);
        packet.length = received - 6;
        int index = 0;
        unsigned char* found = nullptr;
        if (count > 0) {
            unsigned char* entry = At<unsigned char*>(owner, 0x14u);
            for (;;) {
                found = entry;
                if (At<unsigned>(entry, 8u) == sender[0] &&
                    At<unsigned>(entry, 0xcu) == sender[1]) {
                    break;
                }
                ++index;
                entry += 0x45c;
                if (index >= count) {
                    break;
                }
            }
        }
        if (index < count) {
            VoicePacketProtocol::Receive(
                reinterpret_cast<audio::NetworkVoiceSlot*>(found),
                static_cast<audio::NetworkVoiceEngineState*>(owner),
                reinterpret_cast<const VoicePacketPeer*>(sender),
                reinterpret_cast<VoicePacket*>(&packet), received);
        } else if (SameTag(packet.data, &PacketTags().greeting)) {
            VoicePacketProtocol::Greet(
                static_cast<audio::NetworkVoiceEngineState*>(owner),
                reinterpret_cast<VoicePacket*>(&packet),
                reinterpret_cast<const VoicePacketPeer*>(sender), received);
        } else if (!SameTag(packet.data, &PacketTags().disconnect)) {
            VoiceDatagramEndpoint::Send(
                At<VoiceEndpointState*>(owner, 0u),
                reinterpret_cast<const VoicePacketPeer*>(sender),
                &PacketTags().disconnect, sizeof(PacketTags().disconnect));
        }
    }
    runtime::StackCookie::Check(cookie);
    return received;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00865600, nfs::net::Dispatch_865600);
NFS_DIAGNOSTIC_CODE(0x00865600, nfs::net::Dispatch_865600);
