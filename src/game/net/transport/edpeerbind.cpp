#include "game/net/transport/ipv4_socket_address.h"
#include "game/net/transport/socketrecordprefix.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// 0x00851550 -- the "open" method of the UDP transport driver the game builds
// at 0x00851720.
//
// That constructor lays a flat table of thirteen function pointers over the
// first 0x38 bytes of a 0xFC byte record, and 0x00851550 is the one in slot
// +0x18. So this is not called by name anywhere in the image: everything
// reaches it through the slot, and the record it gets as its first argument is
// the driver itself. Its neighbours in the table are 0x00851410 (which shares
// the name hash below) and 0x00851020.
//
// The record: +0x7C the next driver on the global list at 0x009C3CFC, +0x80
// the socket record, +0x84 sixteen bytes of peer address, +0x94 the state word
// (one here means "constructed, not yet open"), +0x98 the hash of the tail of
// the name, +0xE0 a field this call clears.
//
// cdecl -- bare `ret`, and `ecx` is written before it is read (`lea
// ecx,[esp+0x14]` at 0x0085156B) -- with two stack arguments: the driver at
// [esp+0x50] on entry and the address text at [esp+0x54] once ebp is down.
//
// The text is `host:port` or `host:port:peerport`. 0x0083FBB0 reports which of
// the three parts were there as bits 1, 2 and 4, and both of the first two are
// required (`and eax,3; cmp al,3` at 0x008515AB). When the third is missing
// the two ports are derived from the one that was given: the peer keeps it and
// this side binds to one past it. That asymmetry is the whole reason there are
// two sockaddrs on the frame.
//
// The walk over 0x009C3CFC is a search for a driver that is already bound to
// the same local address -- it asks each one's socket record what it is bound
// to ('bind') and compares. A hit means the socket is shared rather than
// opened again; a miss, or a driver with no socket record, means a fresh
// SOCK_DGRAM socket bound to the local sockaddr. The second bind, with the
// port bytes zeroed, is the fallback to an ephemeral port.
//
//   -3  the address text did not parse    -4  no socket record could be had
//   -5  neither bind succeeded            otherwise 0x00851080's answer
//
// The security cookie of the original (0x00906980 into the slot under the
// frame, 0x007D6CB0 before every return) is MSVC 7.1's /GS check. There is no
// cookie slot of ours for it to protect, so it is not reproduced -- the same
// reason src/game/net/legacy/paramtext.cpp and src/game/net/legacy/endpoints.cpp give.

namespace nfs::net {
void NFS_REGPARM3 HashTail_84fc80(const char* text, int unusedEdx,
                                  int unusedEcx, void* self);
}  // namespace nfs::net

namespace nfs::net {
}  // namespace nfs::net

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

// 0x00851080 takes all three of its arguments in registers and none on the
// stack: the driver in eax (`mov esi,eax` is its first instruction), the
// socket record in ebx (it is what goes to 0x0084AF40 on the refusal path) and
// the sixteen byte address in edi (`mov ecx,DWORD PTR [edi]` and the three
// dwords after it). Its caller loads them at 0x008516FE, 0x00851700 and
// 0x008516FA, and cleans nothing after the `call`.
//
// No convention GCC knows delivers ebx and edi, and no macro in
// src/core/preserve.h passes this particular triple, so the thunk is written
// out -- the same shape as PostRequestSlot in src/game/net/rooms/roomrequests.cpp.
// ebx and edi are callee-saved and go down first; the two loads then read the
// arguments at eight past where they started. ecx carries the target because
// eax is an argument here, and 0x00851080 reads neither ecx nor edx.
__attribute__((naked)) int OpenBoundSocket_851080(void* /*driver*/,
                                                  void* /*record*/,
                                                  const void* /*address*/) {
    __asm__ volatile("push %%ebx\n\t"
                     "push %%edi\n\t"
                     "mov 0xc(%%esp), %%eax\n\t"
                     "mov 0x10(%%esp), %%ebx\n\t"
                     "mov 0x14(%%esp), %%edi\n\t"
                     "mov " NFS_ASM_IMM(0) ", %%ecx\n\t"
                     "call *%%ecx\n\t"
                     "pop %%edi\n\t"
                     "pop %%ebx\n\t"
                     "ret" ::"i"(0x00851080u));
    __builtin_unreachable();
}

// AF_INET and nothing else. Written a byte at a time, as
// src/game/net/transport/listensocketup.cpp writes the same sixteen bytes for the
// listening half of this family: every access to the buffer is then a byte
// access, and the two-byte and four-byte fields inside it never become a
// second type over the same address.
void ClearAddress(unsigned char* address) {
    address[0] = 2;
    for (int index = 1; index < 16; ++index) {
        address[index] = 0;
    }
}

}  // namespace

// ------------------------------------------------------------ udp driver --

int OpenPeer_851550(void* driver, const char* text) {
    unsigned char local[16];
    unsigned char peer[16];
    ClearAddress(local);
    ClearAddress(peer);

    unsigned host = 0;
    int localPort = 0;
    int peerPort = 0;
    const int parsed =
        net::IPv4SocketAddress::ParseFields(&host, &localPort, &peerPort, text);
    if ((parsed & 3) != 3) {
        return -3;
    }

    // One port for both ends: the peer keeps it, this side takes the next.
    if (peerPort == 0) {
        peerPort = localPort;
        localPort = localPort + 1;
    }
    local[2] = static_cast<unsigned char>(static_cast<unsigned>(localPort) >> 8);
    local[3] = static_cast<unsigned char>(localPort);

    net::HashTail_84fc80(text, 0, 0, driver);

    // A driver already bound to this same local address lends its socket
    // record rather than a second socket being opened on the port.
    void* record = nullptr;
    for (void* other = NFS_OBJ(bss_009C3CFC); other != nullptr;
         other = At<void*>(other, 0x7c)) {
        if (other == driver) {
            continue;
        }
        void* const theirs = At<void*>(other, 0x80);
        if (theirs == nullptr) {
            continue;
        }
        unsigned char bound[16];
        if (SocketRecordPrefix::Query(static_cast<SocketRecordPrefix*>(theirs), 0x62696e64u, bound, 0x10) <
            0) {
            continue;  // 'bind'
        }
        if (net::IPv4SocketAddress::Compare(local, bound) != 0) {
            continue;
        }
        record = At<void*>(other, 0x80);
        break;
    }

    if (record == nullptr) {
        record = SocketRecordPrefix::Open(2, 2, 0);
        if (record == nullptr) {
            return -4;
        }
        if (SocketRecordPrefix::BindLocal(static_cast<SocketRecordPrefix*>(record), local, 0x10) < 0) {
            // Second try on an ephemeral port: the same buffer with the port
            // bytes cleared, written where the original writes them, between
            // the arguments of the retry.
            local[2] = 0;
            local[3] = 0;
            if (SocketRecordPrefix::BindLocal(static_cast<SocketRecordPrefix*>(record), local, 0x10) <
                0) {
                SocketRecordPrefix::Close(reinterpret_cast<SocketRecordPrefix*>(record));
                return -5;
            }
        }
    }

    // The peer address, in network order both times: the host bytes most
    // significant first, then the port.
    peer[7] = static_cast<unsigned char>(host);
    peer[6] = static_cast<unsigned char>(host >> 8);
    peer[5] = static_cast<unsigned char>(host >> 16);
    peer[4] = static_cast<unsigned char>(host >> 24);
    peer[3] = static_cast<unsigned char>(peerPort);
    peer[2] = static_cast<unsigned char>(static_cast<unsigned>(peerPort) >> 8);

    At<unsigned>(driver, 0xe0) = 0u;
    return OpenBoundSocket_851080(driver, record, peer);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00851550, nfs::net::OpenPeer_851550);
NFS_DIAGNOSTIC_CODE(0x00851550, nfs::net::OpenPeer_851550);
