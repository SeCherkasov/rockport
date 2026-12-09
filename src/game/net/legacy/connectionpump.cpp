#include "game/time/clock.h"
#include "game/net/transport/socketrecordprefix.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

// 0x0084E1C0 -- one turn of a stream connection, and 0x0084E090, the small
// helper beside it that writes down where both ends of that connection are.
//
// The object is the socket record the band at 0x0084B000 hands out: the socket
// itself at +0x80, the state at +0x94, and two byte rings of framed records.
// A record is four bytes of arrival tick, a signed word of body length, then
// the body; the reader keeps how much of the current one it already holds at
// +0x9C. The read ring is base +0xB0, stride +0xA0, size +0xA4, write cursor
// +0xA8, read cursor +0xAC; the write ring is base +0xCC, stride +0xBC, size
// +0xC0, write cursor +0xC4, read cursor +0xC8, and +0xB8 how much of the
// record under the read cursor has gone out already -- negative when none has.
// Three handlers hang off the object: +0x3C for a record that arrived, +0x38
// for one about to leave, +0x218 for the close. +0x210 counts the handlers
// running right now and +0x214 remembers that a close is owed.
//
// The states are 2 (connecting), 3 (listening), 4 (open) and 5 (broken). Two
// of them step forward here: a connect that 0x0084B350 says has completed, and
// a listener that 0x0084B0B0 hands a connection -- the latter closes the
// listening socket, puts the accepted one in its place and arms it with the
// acceptor at 0x0084E570. Both then take the endpoints down.
//
// The answer is the number of bytes read this turn, and nothing else: bytes
// sent are not counted. MSVC keeps it in the frame slot the whole way, which
// is why a turn that never reaches the read loop answers zero.
//
// The two loops run until the state stops being 4: every handler is called
// from inside them and any of them may close the connection. The idle write
// ring gets an empty record every 0x32 ticks, which is the keepalive.
//
// 0x0084E1C0 is thiscall with no stack arguments; 0x0084E090 takes the object
// in esi and nothing at all on the stack. The /GS cookie both of them carry is
// compiler scaffolding and is deliberately left out.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// SocketRecordPrefix::Query owns the cdecl four-word socket questions.

// 0x0084B0B0 -- ours, nfs::net::Accept_84b0b0. cdecl, three words.

// 0x0084AF40 -- the socket close. cdecl, one word.

// 0x0084B560 -- ours, SocketRecordPrefix::ConfigureNotifications. cdecl, five words.

// 0x0084B1E0 -- SocketRecordPrefix::ReceiveDatagram. cdecl, six words.

// 0x0084B110 -- SocketRecordPrefix::SendPacket. cdecl, six words.

// 0x0084BCB0 -- ours, nfs::time::TickCount: a bare jmp through GetTickCount.

// The three handlers the object carries, all cdecl.
using RecordFn = void(void* self, unsigned char* body, int length,
                      unsigned stamp);
using LeavingFn = void(void* self, unsigned char* body, int length, int zero);
using ClosedFn = void(void* self, int reason);

constexpr unsigned kAcceptor = 0x0084e570u;

constexpr unsigned kPeer = 0x70656572u;   // the four bytes 'p','e','e','r'
constexpr unsigned kBind = 0x62696e64u;   // the four bytes 'b','i','n','d'
constexpr unsigned kStat = 0x73746174u;   // the four bytes 's','t','a','t'

// The address 0x0084B350 fills in is a sockaddr_in: family at 0, port at 2 and
// 3, the four bytes of the address at 4 through 7, all in network order. Both
// halves are read back by hand rather than through ntohs and ntohl -- the
// original makes no call there.
unsigned AddressOf(const unsigned char* address) {
    unsigned value = address[4];
    value = (value << 8) | address[5];
    value = (value << 8) | address[6];
    value = (value << 8) | address[7];
    return value;
}

unsigned short PortOf(const unsigned char* address) {
    return static_cast<unsigned short>((address[2] << 8) | address[3]);
}

// The body of 0x0084E090, behind the thunk that takes the object out of esi.
//
// Both halves write the port to +0x78, the peer's first and the local one
// second, so what stays there is the local port and the peer's is lost. That is
// the original's, not a slip in reading it: the two stores are 0x0084E0F4 and
// 0x0084E138 and both name the same word.
void RefreshEndpoints_84e090Body(void* self) {
    unsigned char address[0x10];

    SocketRecordPrefix::Query(static_cast<SocketRecordPrefix*>(At<void*>(self, 0x80)), kPeer, address, 0x10);
    At<unsigned>(self, 0x74) = AddressOf(address);
    At<unsigned short>(self, 0x78) = PortOf(address);

    SocketRecordPrefix::Query(static_cast<SocketRecordPrefix*>(At<void*>(self, 0x80)), kBind, address, 0x10);
    At<unsigned>(self, 0x70) = AddressOf(address);
    At<unsigned short>(self, 0x78) = PortOf(address);
}

}  // namespace

NFS_TAKE_ESI_CDECL_R(0, void, RefreshEndpoints_84e090,
                     ([[maybe_unused]] void* self),
                     RefreshEndpoints_84e090Body)

namespace {

// The same object in esi, this time on the way out: our own replacement sits at
// 0x0084E090, so the call has to reach the address rather than the body.
NFS_PASS_ESI_CDECL_R(0, void, RefreshEndpoints,
                     ([[maybe_unused]] void* self), 0x0084e090u)

}  // namespace

int NFS_THISCALL PumpConnection_84e1c0(void* self) {
    int total = 0;

    if (At<int>(self, 0x94) == 2) {
        // A connect is done the moment the socket says so; nothing is read out
        // of the answer, only its sign.
        if (SocketRecordPrefix::Query(static_cast<SocketRecordPrefix*>(At<void*>(self, 0x80)), kStat, nullptr,
                                       0) > 0) {
            At<int>(self, 0x94) = 4;
            RefreshEndpoints(self);
        }
    }

    if (At<int>(self, 0x94) == 3) {
        unsigned char address[0x10];
        int length = 0x10;
        void* const accepted = SocketRecordPrefix::Accept(
            static_cast<SocketRecordPrefix*>(At<void*>(self, 0x80)), address, &length);
        if (accepted != nullptr) {
            SocketRecordPrefix::Close(reinterpret_cast<SocketRecordPrefix*>(At<void*>(self, 0x80)));
            At<void*>(self, 0x80) = accepted;
            At<void*>(self, 0x48) = accepted;
            SocketRecordPrefix::ConfigureNotifications(
                static_cast<SocketRecordPrefix*>(accepted), 2u, 0x64u, self,
                CodeAddress<NfsCodePtr>(kAcceptor));
            At<int>(self, 0x94) = 4;
            RefreshEndpoints(self);
        }
    }

    while (At<int>(self, 0x94) == 4) {
        const int head = At<int>(self, 0xa8);
        if ((At<int>(self, 0xa0) + head) % At<int>(self, 0xa4) ==
            At<int>(self, 0xac)) {
            break;  // the read ring is full
        }

        unsigned char* const slot =
            static_cast<unsigned char*>(At<void*>(self, 0xb0)) + head;
        const int have = At<int>(self, 0x9c);
        int want = 2;
        if (have >= 2) {
            want = At<short>(slot, 0x4) + 2;
        }
        want -= have;

        const int taken = SocketRecordPrefix::ReceiveDatagram(
            reinterpret_cast<SocketRecordPrefix*>(At<void*>(self, 0x80)), slot + 4 + have, want, 0, nullptr, nullptr);
        if (taken == 0) {
            break;
        }
        if (taken < 0) {
            At<int>(self, 0x94) = 5;
            break;
        }

        const unsigned now = ::nfs::time::TickCount();
        At<unsigned>(self, 0xd8) = now;
        if (have == 0) {
            At<unsigned>(slot, 0x0) = now;
        }

        total += taken;
        const int held = have + taken;
        At<int>(self, 0x9c) = held;

        if (held < 2 || held < At<short>(slot, 0x4) + 2) {
            continue;
        }
        At<int>(self, 0x9c) = 0;
        if (At<short>(slot, 0x4) == 0) {
            continue;
        }

        // A whole record. The cursor moves before the handler runs, so a
        // handler that pumps this same object again sees the record gone.
        At<int>(self, 0x210) += 1;
        At<int>(self, 0xa8) =
            (At<int>(self, 0xa0) + At<int>(self, 0xa8)) % At<int>(self, 0xa4);
        RecordFn* const arrived = At<RecordFn*>(self, 0x3c);
        if (arrived != nullptr) {
            arrived(self, slot + 6, At<short>(slot, 0x4),
                    At<unsigned>(slot, 0x0));
        }
        At<int>(self, 0x210) -= 1;
        At<int>(self, 0x214) |= 1;
    }

    if (At<int>(self, 0x94) == 4) {
        if (At<int>(self, 0xb8) < 0 &&
            At<int>(self, 0xc4) == At<int>(self, 0xc8) &&
            ::nfs::time::TickCount() >
                At<unsigned>(self, 0xd4) + 0x32u) {
            // Nothing has gone out for a while: put an empty record in the
            // write ring so the peer hears something.
            unsigned char* const slot =
                static_cast<unsigned char*>(At<void*>(self, 0xcc)) +
                At<int>(self, 0xc4);
            At<unsigned>(slot, 0x0) = ::nfs::time::TickCount();
            At<short>(slot, 0x4) = 0;
            At<int>(self, 0xc4) = (At<int>(self, 0xbc) + At<int>(self, 0xc4)) %
                                  At<int>(self, 0xc0);
        }
    }

    while (At<int>(self, 0x94) == 4) {
        const int tail = At<int>(self, 0xc8);
        if (At<int>(self, 0xb8) < 0) {
            if (At<int>(self, 0xc4) == tail) {
                break;  // nothing waiting to go out
            }
            LeavingFn* const leaving = At<LeavingFn*>(self, 0x38);
            At<int>(self, 0xb8) = 0;
            if (leaving != nullptr) {
                unsigned char* const queued =
                    static_cast<unsigned char*>(At<void*>(self, 0xcc)) + tail;
                leaving(self, queued + 6, At<short>(queued, 0x4), 0);
            }
        }

        unsigned char* const record =
            static_cast<unsigned char*>(At<void*>(self, 0xcc)) +
            At<int>(self, 0xc8);
        const int gone = At<int>(self, 0xb8);
        const int sent = SocketRecordPrefix::SendPacket(
            reinterpret_cast<SocketRecordPrefix*>(At<void*>(self, 0x80)), record + 4 + gone,
            At<short>(record, 0x4) - gone + 2, 0, nullptr, 0);
        if (sent <= 0) {
            break;
        }

        At<unsigned>(self, 0xd4) = ::nfs::time::TickCount();
        const int done = gone + sent;
        At<int>(self, 0xb8) = done;
        if (done == At<short>(record, 0x4) + 2) {
            At<int>(self, 0xb8) = -1;
            At<int>(self, 0xc8) =
                (At<int>(self, 0xbc) + At<int>(self, 0xc8)) %
                At<int>(self, 0xc0);
        }
    }

    // The close the handlers asked for, deferred until none of them is running.
    if (At<int>(self, 0x210) == 0 && At<int>(self, 0x214) != 0) {
        const int reason = At<int>(self, 0x214);
        At<int>(self, 0x210) += 1;
        ClosedFn* const closed = At<ClosedFn*>(self, 0x218);
        if (closed != nullptr) {
            closed(self, reason);
        }
        At<int>(self, 0x210) -= 1;
        At<int>(self, 0x214) = 0;
    }

    return total;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0084e090, nfs::net::RefreshEndpoints_84e090);
NFS_DIAGNOSTIC_CODE(0x0084e090, nfs::net::RefreshEndpoints_84e090);
NFS_BIND_CODE(0x0084e1c0, nfs::net::PumpConnection_84e1c0);
NFS_DIAGNOSTIC_CODE(0x0084e1c0, nfs::net::PumpConnection_84e1c0);
