#include "game/net/sessions/online_manager_storage.h"
#include "game/net/legacy/onlinemanager.h"
#include "game/net/legacy/bitstreamrecord.h"
#include "game/net/transport/session_packet_dispatcher.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
void CollectFragment_797390(void* buffer);
void DispatchStreamCode_7974f0(void* stream);
void KeepPeak_792060(void* stream);
void ReadHeaderAndPublish_797290(void* stream);
void ReceiveClock_7920b0(void* stream);
void ReceiveFragment_797450(void* wire);
void Receive_791f70(void* stream);
void ReportPair_792140(void* stream);
void SkipBitAndReset_79f3e0(void* reader);
void Stamp_791ff0(void* stream);
}  // namespace nfs::net


// One body: 0x0079F720, the demultiplexer that stands between the socket read
// and the thirteen handlers of the peer protocol.
//
// cdecl, plain `ret`. The single call site (0x007A02F0) pushes three words --
// the buffer, a word-sized length and one more word off its own frame -- and
// the body reads only the first two; the third is left declared here because
// cdecl means the caller takes it back either way.
//
// The body copies the packet into a bit stream of its own before reading a
// single field out of it. That copy is not defensive: the stream object is the
// buffer, and the three words behind it are what 0x0078A3A0 walks. The layout
// is 0x400 bytes of data, then the length in bits at +0x400, then the bit
// position at +0x404, then a byte at +0x408 -- exactly the 0x40C bytes the
// prologue reserves. Nothing bounds the copy against 0x400; that is the
// original's arithmetic and it is transcribed as it stands.
//
// The field is read with the bit width the game keeps at 0x009B46D4 and the
// result is offset by the byte at 0x009B46D8 before it selects a branch. The
// addition is eight bits wide -- `add al,dl` at 0x0079F78C -- so it wraps, and
// the refusal that follows it (`cmp al,0x10; jae`) is the only bound the index
// gets. The second bound the original writes right after it, `cmp eax,0xf;
// ja`, cannot fire once the first has passed.
//
// Three of the sixteen slots of the table at 0x0079F8B4 -- 3, 8 and 11 -- go
// to the same address as the out-of-range refusal, so they do nothing at all.
// Slot 5 also ignores the packet. Slot 13 handles player state on the
// online manager at 0x009B0FA0.

namespace nfs::net {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

using Stream = BitStreamRecord;


using HandlerFn = void(void* stream);

constexpr auto kFieldWidth = NFS_DATA_LOCATION(bss_009B45A8, 0x12c);  // how many bits the tag takes
constexpr auto kFieldBase = NFS_DATA_LOCATION(bss_009B45A8, 0x130);   // what is added to it
constexpr auto kMember = NFS_DATA_LOCATION(onlineManagerStorage);      // owner of slot 13

}  // namespace

// ---------------------------------------------------------------------------
// 0x0079F720. cdecl, plain `ret`.
// ---------------------------------------------------------------------------
void DispatchPeerPacket_79f720(const void* packet, unsigned bytes, unsigned) {
    Stream stream;
    stream.payload[0] = 0;
    stream.field_404 = 0;
    ::nfs::CopyBlock(stream.payload, packet, bytes);
    stream.field_408 = 0;
    const unsigned bitLength = bytes * 8u;
    __builtin_memcpy(&stream.field_400, &bitLength, 4);

    unsigned tag = 0;
    ::nfs::net::BitStreamRecord::Read(&stream, &tag,
        Global<int>(NFS_LOCATION_ADDRESS(kFieldWidth)));

    // 0x0079F782..0x0079F7A4. Eight-bit addition, then the one bound that
    // matters.
    const unsigned char slot = static_cast<unsigned char>(
        Global<unsigned char>(NFS_LOCATION_ADDRESS(kFieldBase)) + static_cast<unsigned char>(tag));
    if (slot >= 0x10u) {
        return;
    }

    switch (slot) {
        case 0:
            ::nfs::Named<HandlerFn>(&::nfs::net::ReadHeaderAndPublish_797290)(&stream);
            return;
        case 1:
            ::nfs::Named<HandlerFn>(&::nfs::net::CollectFragment_797390)(&stream);
            return;
        case 2:
            ::nfs::Named<HandlerFn>(&::nfs::net::Receive_791f70)(&stream);
            return;
        case 4:
            ::nfs::Named<HandlerFn>(&::nfs::net::Stamp_791ff0)(&stream);
            return;
        case 5:
            return;
        case 6:
            ::nfs::Named<HandlerFn>(&::nfs::net::KeepPeak_792060)(&stream);
            return;
        case 7:
            ::nfs::Named<HandlerFn>(&::nfs::net::ReceiveFragment_797450)(&stream);
            return;
        case 9:
            ::nfs::Named<HandlerFn>(&::nfs::net::SkipBitAndReset_79f3e0)(&stream);
            return;
        case 10:
            ::nfs::Named<HandlerFn>(&::nfs::net::ReportPair_792140)(&stream);
            return;
        case 12:
            ::nfs::Named<HandlerFn>(&::nfs::net::DispatchStreamCode_7974f0)(&stream);
            return;
        case 13:
            reinterpret_cast<OnlineManager*>(NFS_LOCATION_ADDRESS(kMember))->ReceivePlayerState(&stream);
            return;
        case 14:
            SessionPacketDispatcher::SelectParticipant(&stream);
            return;
        case 15:
            ::nfs::Named<HandlerFn>(&::nfs::net::ReceiveClock_7920b0)(&stream);
            return;
        default:
            // Slots 3, 8 and 11 share the refusal's address.
            return;
    }
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0079f720, nfs::net::DispatchPeerPacket_79f720);
NFS_DIAGNOSTIC_CODE(0x0079f720, nfs::net::DispatchPeerPacket_79f720);
