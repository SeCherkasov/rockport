#include "game/net/sessions/state_publication.h"
#include "game/time/clock.h"
#include "game/net/legacy/bitstreamrecord.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
void Publish_7921d0(int , void* record, int extra);
}  // namespace nfs::net
namespace nfs::time {
}  // namespace nfs::time



// SendState, EA library unit 00.

namespace nfs::net {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x0045CE40 bGetTicker: cdecl, no words.

// The 0x40C-byte packet the stream writer fills: 0x400 bytes of payload,
// write and read positions, an active flag.
struct Packet_792230 : ::nfs::net::BitStreamRecord {};
static_assert(sizeof(Packet_792230) == sizeof(::nfs::net::BitStreamRecord));

using Publish792230Fn = void(int kind, void* packet, int flag);

// 0x00792230, 160 bytes. Stores the state in 0x009B41FC; above 2 (signed,
// `jle` at 0x00792247) builds a packet: the field of kind 11 (11 clamped
// to [[0x009B46D8], [0x009B46DC]], less the floor, in [0x009B46D4] bits),
// the state in 32 bits, for state 6 also bGetTicker in 32 bits, and
// publishes it as kind 11 (0x007921D0). Cdecl, bare `ret`.
void PublishBrowserState(int state) {
    Global<int>(NFS_AT(bss_009B41FC)) = state;
    if (state <= 2) {
        return;
    }
    const int floor = NFS_OBJ(bss_009B45A8, .low);
    Packet_792230 packet;
    packet.payload[0] = 0u;
    packet.field_400 = 0;
    packet.field_404 = 0;
    packet.field_408 = 1u;
    int chosen = 0xb;
    if (floor > chosen) {
        chosen = floor;
    }
    const int ceiling = NFS_OBJ(bss_009B45A8, .high);
    if (chosen > ceiling) {
        chosen = ceiling;
    }
    ::nfs::net::BitStreamRecord::Write(
        &packet, static_cast<unsigned>(chosen - floor),
        NFS_OBJ(bss_009B45A8, .bit_count));
    ::nfs::net::BitStreamRecord::Write(
        &packet, static_cast<unsigned>(state), 0x20);
    if (state == 6) {
        ::nfs::net::BitStreamRecord::Write(
            &packet, ::nfs::time::ReadTicker(), 0x20);
    }
    ::nfs::Named<Publish792230Fn>(&::nfs::net::Publish_7921d0)(0xb, &packet, 1);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00792230, nfs::net::PublishBrowserState);
NFS_DIAGNOSTIC_CODE(0x00792230, nfs::net::PublishBrowserState);
