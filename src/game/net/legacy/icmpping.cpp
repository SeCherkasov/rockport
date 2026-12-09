#include "game/time/clock.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "game/net/transport/socketrecordprefix.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::time {
unsigned TickCount();
}  // namespace nfs::time



// The ICMP echo request of the latency probe: an IPv4 header, the echo
// header and a payload built on the stack and sent as a raw datagram.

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

// 0x0084BCB0 -- the tick in milliseconds (a jump through the import slot
// 0x008900A4), no arguments.
// 0x0084B110 -- cdecl (connection, data, length, 0, address, address
// size); negative on failure.
// 0x007D6CB0: the /GS cookie check, the saved word in ecx.

// The body of 0x00856070; the thunk below hands it edx and ebx.
//
// 0x00856083..0x008560AA: no prober is -1; a negative length is the text's
//   own, terminator included.
// 0x008560AD..0x0085617D: the sockaddr (family 2, port 0, the address in
//   network order), and in a zeroed 0x424-byte packet the IPv4 header
//   (0x45, the TTL from prober+0x38, protocol 1, the destination), the echo
//   header (type 8, the tag byte, the sequence -- prober+0x4 plus one,
//   stored back first -- in network order), the magic 0x67535073, the tick
//   and at most 0x400 bytes of payload. The datagram is 0x24 bytes plus the
//   payload rounded up to a word.
// 0x00856185..0x00856209: the ones'-complement sum of the ICMP part, in
//   big-endian halfwords, an odd last byte as the high half.
// 0x00856211..0x00856246: sent to the connection at prober+0x0; a negative
//   answer is -1, anything else answers the sequence.
int SendEchoBody_856070(unsigned address, unsigned char* prober,
                        const char* text, int length, int tag) {
    const unsigned cookie = runtime::StackCookie::Capture();
    int answer = -1;
    if (prober != nullptr) {
        if (length < 0) {
            length = static_cast<int>(::nfs::TextLength(text)) + 1;
        }
        unsigned char where[0x10];
        unsigned char packet[0x424];
        const int sequence = At<int>(prober, 0x4) + 1;
        ::nfs::ZeroWordsBlock(packet, 0x109);
        At<unsigned short>(where, 0x0) = 2;
        At<unsigned short>(where, 0x2) = 0;
        where[0x4] = static_cast<unsigned char>(address >> 24);
        where[0x5] = static_cast<unsigned char>(address >> 16);
        where[0x6] = static_cast<unsigned char>(address >> 8);
        where[0x7] = static_cast<unsigned char>(address);
        At<unsigned>(where, 0x8) = 0;
        At<unsigned>(where, 0xc) = 0;
        packet[0x10] = static_cast<unsigned char>(address >> 24);
        packet[0x11] = static_cast<unsigned char>(address >> 16);
        packet[0x12] = static_cast<unsigned char>(address >> 8);
        packet[0x13] = static_cast<unsigned char>(address);
        packet[0x8] = At<unsigned char>(prober, 0x38);
        At<int>(prober, 0x4) = sequence;
        packet[0x1a] = static_cast<unsigned char>(sequence >> 8);
        packet[0x1b] = At<unsigned char>(prober, 0x4);
        if (length > 0x400) {
            length = 0x400;
        }
        packet[0x0] = 0x45;
        packet[0x9] = 0x1;
        packet[0x14] = 0x8;
        packet[0x18] = static_cast<unsigned char>(tag);
        packet[0x19] = 0;
        ::nfs::CopyBlock(packet + 0x24, text, static_cast<unsigned>(length));
        const int size = ((length + 3) & 0x7ffc) + 0x24;
        At<unsigned>(packet, 0x1c) = 0x67535073u;
        At<unsigned>(packet, 0x20) =
            ::nfs::time::TickCount();

        unsigned sum = 0;
        const unsigned char* at = packet + 0x14;
        int left = size - 0x14;
        while (left > 1) {
            sum += static_cast<unsigned>(at[0]) << 8;
            sum += at[1];
            at += 2;
            left -= 2;
        }
        if (left > 0) {
            sum += static_cast<unsigned>(at[0]) << 8;
        }
        sum = (sum >> 16) + (sum & 0xffffu);
        sum = ~((sum >> 16) + (sum & 0xffffu));
        packet[0x17] = static_cast<unsigned char>(sum);
        packet[0x16] = static_cast<unsigned char>(sum >> 8);

        if (SocketRecordPrefix::SendPacket(
            reinterpret_cast<SocketRecordPrefix*>(At<void*>(prober, 0x0)), packet, size, 0, where, 0x10) >= 0) {
            answer = At<int>(prober, 0x4);
        }
    }
    runtime::StackCookie::Check(cookie);
    return answer;
}

}  // namespace

// 0x00856070, 471 bytes. Send one ICMP echo request: the destination in
// edx (host order; `mov eax,edx` at 0x008560B4, never written first), the
// prober in ebx (`cmp ebx,ecx` at 0x00856083), then (text, length, tag) on
// the stack; cdecl, bare `ret`, the callers 0x008563B0, 0x008563D0 and
// 0x00856410 load both registers and clear three words. The answer in eax
// is the sequence sent, or -1. The aligned frame only places the locals.
NFS_TAKE_EDX_EBX_CDECL_R(3, int, SendEcho_856070,
                         ([[maybe_unused]] unsigned address,
                          [[maybe_unused]] unsigned char* prober,
                          [[maybe_unused]] const char* text,
                          [[maybe_unused]] int length,
                          [[maybe_unused]] int tag),
                         SendEchoBody_856070)

}  // namespace nfs::net

NFS_BIND_CODE(0x00856070, nfs::net::SendEcho_856070);
NFS_DIAGNOSTIC_CODE(0x00856070, nfs::net::SendEcho_856070);
