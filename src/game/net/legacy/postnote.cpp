#include "core/hook.h"
#include "game/net/transport/network_word_order.h"
#include "core/original.h"
#include "core/preserve.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// Band F: 0x0083EDB0.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// The driver is not an object with a vtable: the original reads the table word
// and hands that very word to the slot behind it -- `mov eax,DWORD PTR [esi];
// push eax; call DWORD PTR [eax+0x28]` at 0x0083EDBD, and the same shape at
// 0x0083EE89. So the slot sits at `driver + offset` and not one dereference
// deeper. The same reading is written out in src/game/net/transport/takepacket.cpp.
template <class Fn>
inline Fn* Slot(void* driver, unsigned offset) {
    return reinterpret_cast<Fn*>(At<void*>(driver, offset));
}

using AskFn = unsigned(void*);
using SendFn = int(void*, void*, int, int);

constexpr unsigned kLength = 0x0004u;  // packet: payload length, two bytes
constexpr unsigned kKind = 0x0006u;    // packet: its own kind byte
constexpr unsigned kBody = 0x0008u;    // packet: where the payload starts

constexpr unsigned kDriver = 0x0000u;
constexpr unsigned kLastSent = 0x0008u;
constexpr unsigned kHeardAt = 0x000cu;   // our clock when we last heard them
constexpr unsigned kTheirClock = 0x0010u;
constexpr unsigned kStampedAt = 0x0014u;  // when a trailer last went out
constexpr unsigned kTripMean = 0x001cu;
constexpr unsigned kTripSpread = 0x0020u;
constexpr unsigned kBytesOut = 0x0038u;
constexpr unsigned kSentAt = 0x0040u;
constexpr unsigned kIdleA = 0x0048u;
constexpr unsigned kIdleB = 0x0050u;
constexpr unsigned kTotalBytes = 0x0184u;
constexpr unsigned kTotalPackets = 0x0188u;
constexpr unsigned kOpen = 0x01d8u;

constexpr unsigned kHasTrailer = 0x40u;
constexpr unsigned kTrailerBytes = 0x0cu;

// ---------------------------------------------------------------------------
// The body of 0x0083EDB0 -- put one packet on the wire, adding the round-trip
// trailer when it is time to.
//
// The connection is in esi and the packet in eax, and nothing at all is on the
// stack: `mov edi,eax` and `mov eax,DWORD PTR [esi]` are the first two
// instructions and neither register is written before it is read. The `ret` is
// bare and the answer is carried in eax.
//
// Three answers. A connection with +0x1D8 clear answers one and sends nothing
// (0x0083EDD1); a packet whose payload is over 0x200 bytes answers minus one
// (0x0083EDE5); everything else answers whatever the driver's send slot
// answered, carried out of the call untouched.
//
// The trailer is twelve bytes appended to the payload -- the far end's clock as
// we reckon it, our own clock, and half our round-trip estimate -- each put on
// the wire in network order. It goes on when the packet already asks for it
// (the 0x40 bit of the kind byte) or when a quarter of a second has passed
// since the last one went (0x0083EDFA, unsigned). Its shape is read back by
// 0x0083EF10 on the other side, which is why the middle word is our clock and
// the first is theirs.
//
// The kind byte is copied to the end of the payload before the send
// (0x0083EE69), so the payload the driver is given is one byte longer than
// +0x4 says. The fourth argument of the send slot is a flag and not a length:
// it is one exactly when the kind byte with the trailer bit masked off is six
// (`and cl,0xbf; sub cl,0x6; neg cl; sbb ecx,ecx; inc ecx`).
//
// A trailer that was added here is taken off again after the send
// (0x0083EE98), so the packet the caller owns is left as it was found.
int PostNoteBody(void* self, void* packet) {
    void* const driver = At<void*>(self, kDriver);
    const unsigned now = Slot<AskFn>(driver, 0x28)(driver);

    if (At<int>(self, kOpen) == 0) {
        return 1;
    }
    if (At<unsigned short>(packet, kLength) > 0x200u) {
        return -1;
    }

    int added = 0;
    if ((At<unsigned char>(packet, kKind) & kHasTrailer) != 0 ||
        now - At<unsigned>(self, kStampedAt) > 0xfau) {
        const unsigned ours = NetworkWordOrder::Reverse32(now);
        const unsigned theirs = NetworkWordOrder::Reverse32(
            At<unsigned>(self, kTheirClock) - At<unsigned>(self, kHeardAt) +
            now);

        // The original works the half out signed and rounds toward zero:
        // `lea eax,[edx+eax*1+0x1]; cdq; sub eax,edx; sar eax,1`.
        const int half =
            (At<int>(self, kTripSpread) + At<int>(self, kTripMean) + 1) / 2;
        const unsigned short trip = NetworkWordOrder::Reverse16(
            static_cast<unsigned short>(half));

        unsigned char* const trailer = static_cast<unsigned char*>(packet) +
                                       At<unsigned short>(packet, kLength) +
                                       kBody;
        At<unsigned>(trailer, 0) = theirs;
        At<unsigned>(trailer, 4) = ours;

        // The original writes only the low half of its local slot here
        // (`mov WORD PTR [esp+0x20],ax` at 0x0083EE34) and reads the whole
        // word back one instruction later, so the top half of this field is
        // whatever its frame happened to hold. Nothing reads it: 0x0083EF10
        // hands the field to the two-byte swap at 0x0083FAA0. We write zero.
        At<unsigned>(trailer, 8) = trip;

        At<unsigned short>(packet, kLength) = static_cast<unsigned short>(
            At<unsigned short>(packet, kLength) + kTrailerBytes);
        At<unsigned char>(packet, kKind) = static_cast<unsigned char>(
            At<unsigned char>(packet, kKind) | kHasTrailer);
        added = 1;
    }

    const unsigned char kind = At<unsigned char>(packet, kKind);
    static_cast<unsigned char*>(packet)[kBody +
                                        At<unsigned short>(packet, kLength)] =
        kind;

    const int plain = (kind & ~kHasTrailer) == 6 ? 1 : 0;
    const int sent = Slot<SendFn>(driver, 0x2c)(
        driver, static_cast<unsigned char*>(packet) + kBody,
        At<unsigned short>(packet, kLength) + 1, plain);

    if (added != 0) {
        At<unsigned short>(packet, kLength) = static_cast<unsigned short>(
            At<unsigned short>(packet, kLength) - kTrailerBytes);
        At<unsigned char>(packet, kKind) = static_cast<unsigned char>(
            At<unsigned char>(packet, kKind) ^ kHasTrailer);
    }

    if (sent <= 0) {
        return sent;
    }

    At<unsigned>(self, kLastSent) = now;
    if (added != 0) {
        At<unsigned>(self, kStampedAt) = now;
    }

    const unsigned went = At<unsigned short>(packet, kLength) + 1u;
    At<unsigned>(self, kTotalBytes) += went;
    At<unsigned>(self, kTotalPackets) += 1u;
    At<unsigned>(self, kBytesOut) += At<unsigned short>(packet, kLength) + 1u;
    At<unsigned>(self, kSentAt) = now;

    const unsigned idleA = At<unsigned>(self, kIdleA);
    if (idleA != 0 && now - idleA > 0x64u) {
        At<unsigned>(self, kIdleA) = 0;
        At<unsigned>(self, kIdleB) = now;
    }

    const unsigned idleB = At<unsigned>(self, kIdleB);
    if (idleB != 0 && now - idleB > 0x64u) {
        At<unsigned>(self, kIdleB) = 0;
        At<unsigned>(self, kIdleA) = now;
    }

    return sent;
}

}  // namespace

// ---------------------------------------------------------------------------
// The boundary: the connection in esi, the packet in eax, nothing on the
// stack. Both existing reaches to this address -- the SendNote thunks in
// src/game/net/transport/takepacket.cpp and src/game/net/legacy/tickpointhost.cpp -- name
// the same pair in the same order and the same int answer.
NFS_TAKE_ESI_EAX_CDECL_R(0, int, PostNote_83edb0, (void*, void*), PostNoteBody)

}  // namespace nfs::net

NFS_BIND_CODE(0x0083edb0, nfs::net::PostNote_83edb0);
NFS_DIAGNOSTIC_CODE(0x0083edb0, nfs::net::PostNote_83edb0);
