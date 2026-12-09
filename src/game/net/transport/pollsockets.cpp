#include "game/net/transport/datagram_record.h"
#include "game/net/transport/ipv4_socket_address.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "game/time/clock.h"
#include "game/net/transport/socketrecordprefix.h"
#include "game/net/transport/datagramtransportprefix.h"
// 0x008505E0 -- one turn of the datagram session layer: take at most one
// packet off the sockets of the connection list at 0x009C3CFC (linked through
// +0x7C), hand it to the connection it came from, then run the timers of every
// connection. Called in a loop by 0x00850CE0 and 0x008511B0 while it answers
// more than zero.
//
// The shared receive record is the block at 0x009C3AB0: length, a second word,
// then the 0x220-byte payload whose first two words are the packet type
// (0x009C3AB8) and the connection id (0x009C3ABC). The record at 0x009C3888 is
// the same shape and carries one piece of a bundled packet at a time.
//
// A connection, as this body reads it: +0x5C/+0x64 bytes and packets sent,
// +0x60/+0x68 bytes and packets received, +0x7C next, +0x80 socket, +0x84 the
// peer address (16 bytes, the family word first and the host word at +0x88),
// +0x94 state, +0x98 id, +0xB0/+0xB8 and +0xC8..+0xD0 the queue cursors,
// +0xBC, +0xE0 last send error, +0xE4 last send tick, +0xE8 last receive tick,
// +0xEC/+0xF0/+0xF4/+0xF8 the notification tick, depth, pending code and
// callback.

#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
}  // namespace nfs::net
namespace nfs::time {
unsigned TickCount();
}  // namespace nfs::time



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

// A record of the shape of 0x009C3AB0: two words of header, then the payload.
struct alignas(4) Record8505e0 {
    unsigned char bytes[0x228];
};

// 0x0084BCB0 -- the tick count; bare `ret`, nothing on the stack.

// 0x0084B1E0 -- receive from a socket into a buffer: cdecl, six words, `add
// esp,0x18` at 0x00850665. The last two are the address buffer and its length.

// 0x0084B110 -- send: cdecl, six words, `add esp,0x18` at 0x00850964.

// 0x0083F840 -- compare two addresses: cdecl, two words, `add esp,0x8` at
// 0x0085076A; zero is "the same".
using SameAddress8505e0Fn = int(const void* left, const void* right);

// 0x007D6CB0 -- the frame cookie check, cookie in ecx.

// The callback at +0xF8: cdecl, two words (`add esp,0x8` at 0x00850AAB), the
// connection first and the pending code second.
using Notify8505e0Fn = void(void* conn, unsigned code);

struct DatagramReceiveScratch {
    DatagramRecord piece;
    DatagramRecord incoming;
};
static_assert(offsetof(DatagramReceiveScratch, incoming) == 0x228);
static_assert(sizeof(DatagramReceiveScratch) == 0x450);

DatagramReceiveScratch& ReceiveScratch() {
    static constinit DatagramReceiveScratch scratch{};
    return scratch;
}

}  // namespace

// 0x008505E0, 1783 bytes. cdecl, one stack word, bare `ret`; answers 1 when a
// packet was taken off a socket and 0 when none was.
//
// The one stack word is the caller's tick; the original only ever writes it
// (0x008506F2, the fresh tick of each connection) and never reads what came in.
int PollSockets_8505e0(unsigned now) {
    const unsigned cookie = runtime::StackCookie::Capture();

    // 0x008505F4..0x00850602: the peer address the receive fills, zeroed.
    unsigned address[4] = {0u, 0u, 0u, 0u};
    int result = 0;
    void* matched = nullptr;
    unsigned lastSocket = 0u;
    auto& scratch = ReceiveScratch();
    auto& incoming = scratch.incoming;
    auto& pieceRecord = scratch.piece;

    incoming.header.length_00 = -1;

    // 0x00850628..0x008506C4 -- the first socket, in list order and skipping a
    // socket the previous connection shared, that has a packet.
    void* const head = NFS_OBJ(bss_009C3CFC);
    if (head != nullptr) {
        unsigned socket = 0u;
        for (void* conn = head; conn != nullptr; conn = At<void*>(conn, 0x7c)) {
            const unsigned candidate = At<unsigned>(conn, 0x80);
            if (candidate == 0u || candidate == socket) {
                continue;
            }
            socket = candidate;
            int size = 0x10;
            const int received = SocketRecordPrefix::ReceiveDatagram(
                reinterpret_cast<SocketRecordPrefix*>(socket),
                reinterpret_cast<unsigned char*>(&incoming) +
                    offsetof(DatagramRecordHeader, sequence_bits_08),
                0x220, 0,
                address, &size);
            if (received >= 8 && received <= 0x220) {
                // 0x00850682: the length without the eight bytes of header,
                // and the third word of the address buffer, byte-swapped.
                incoming.header.length_00 = received - 8;
                incoming.header.source_04 = __builtin_bswap32(address[2]);
                result = 1;
                break;
            }
        }
        lastSocket = socket;
    }

    // 0x008506C8..0x00850B26 -- every connection. The head is read again: the
    // receive at 0x00850660 is followed by `mov eax,ds:0x9C3CFC` on both of its
    // exits.
    void* const first = NFS_OBJ(bss_009C3CFC);
    if (first != nullptr) {
        for (void* conn = first; conn != nullptr;
             conn = At<void*>(conn, 0x7c)) {
            now = ::nfs::time::TickCount();
            const int pending = incoming.header.length_00;

            // 0x008506E7..0x0085072F: a bare handshake packet on a connection
            // waiting in state 3 names the connection to be opened below.
            if (matched == nullptr && lastSocket == At<unsigned>(conn, 0x80) &&
                At<int>(conn, 0x94) == 3 && pending == 0) {
                if (incoming.header.sequence_bits_08 == 1 &&
                    At<unsigned>(conn, 0x98) == incoming.header.id_bits_0C) {
                    matched = conn;
                }
            }

            // 0x00850735..0x00850901 -- the packet belongs to this connection.
            if (pending >= 0) {
                const int state = At<int>(conn, 0x94);
                if (state != 3 && state != 5 &&
                    lastSocket == At<unsigned>(conn, 0x80) &&
                    ::nfs::net::IPv4SocketAddress::Compare(
                        static_cast<unsigned char*>(conn) + 0x84,
                        address) == 0) {
                    At<int>(conn, 0x60) += incoming.header.length_00;
                    At<int>(conn, 0x68) += 1;

                    const unsigned type = incoming.header.sequence_bits_08;
                    if (type == 1u || type == 2u || type == 3u) {
                        // 0x008508F1
                        static_cast<DatagramTransportPrefix*>(conn)->ReceiveControl(&incoming, address);
                    } else if (At<int>(conn, 0x94) == 4) {
                        const unsigned from = incoming.header.source_04;
                        if (type == 4u) {
                            // 0x008507C0
                            At<unsigned>(conn, 0xe8) = from;
                            static_cast<DatagramTransportPrefix*>(conn)->AcknowledgeSendWindow(
                                &incoming);
                        } else if (type <= 0x10000000u) {
                            // 0x008508CE
                            At<unsigned>(conn, 0xe8) = from;
                            static_cast<DatagramTransportPrefix*>(conn)->AcknowledgeSendWindow(
                                &incoming);
                            void* const volatile record_cell = &incoming;
                            static_cast<DatagramTransportPrefix*>(conn)->ReceiveRecord(record_cell);
                        } else {
                            // 0x008507E3..0x008508C5 -- a bundle: the top four
                            // bits count the extra pieces, each but the last
                            // sized by the byte just before it, taken from the
                            // end backwards into the record at 0x009C3888.
                            unsigned saved = At<unsigned>(conn, 0xb0);
                            int left = static_cast<int>(type >> 28);
                            pieceRecord.header.sequence_bits_08 =
                                (type & 0x0fffffffu) - (type >> 28);
                            pieceRecord.header.source_04 = from;
                            pieceRecord.header.id_bits_0C =
                                incoming.header.id_bits_0C;
                            At<unsigned>(conn, 0xe8) = from;
                            // The `jl` at 0x0085081E tests a logical shift by
                            // 28 and is never taken.
                            do {
                                int length = incoming.header.length_00;
                                unsigned piece;
                                if (left > 0) {
                                    if (length <= 0) {
                                        left = -1;
                                        break;
                                    }
                                    --length;
                                    incoming.header.length_00 = length;
                                    piece = ::nfs::OpaqueAt<unsigned char>(
                                        reinterpret_cast<unsigned>(incoming.payload))[length];
                                } else {
                                    piece = static_cast<unsigned>(length);
                                }
                                if (length < 0 ||
                                    piece > static_cast<unsigned>(length) ||
                                    piece > sizeof(DatagramRecord::payload)) {
                                    left = -1;
                                    break;
                                }
                                pieceRecord.header.length_bits_00 = piece;
                                length -= static_cast<int>(piece);
                                incoming.header.length_00 = length;
                                ::nfs::CopyBlock(
                                    pieceRecord.payload,
                                    reinterpret_cast<void*>(
                                        reinterpret_cast<unsigned>(incoming.payload) + length),
                                    piece);
                                static_cast<DatagramTransportPrefix*>(conn)->AcknowledgeSendWindow(
                                    &pieceRecord);
                                void* const volatile record_cell = &pieceRecord;
                                if (static_cast<DatagramTransportPrefix*>(conn)->ReceiveRecord(record_cell) < 0) {
                                    left = 0;
                                } else if (left > 0 &&
                                           saved != At<unsigned>(conn, 0xb0)) {
                                    saved = At<unsigned>(conn, 0xb0);
                                }
                                pieceRecord.header.sequence_bits_08 += 1u;
                                --left;
                            } while (left >= 0);
                            (void)saved;
                        }
                    }
                    // 0x00850901
                    incoming.header.length_00 = -1;
                }
            }

            // 0x00850910..0x0085099A -- state 2: resend the handshake every
            // second. The record is the local one at esp+0x40, sent from its
            // payload; the send is 0x0084FD30 written out inline.
            if (At<int>(conn, 0x94) == 2 &&
                now - At<unsigned>(conn, 0xe4) > 0x3e8u) {
                Record8505e0 hello;
                At<unsigned>(hello.bytes, 0x0) = 0u;
                At<unsigned>(hello.bytes, 0x8) = 1u;
                At<unsigned>(hello.bytes, 0xc) = At<unsigned>(conn, 0x98);
                const int sent = SocketRecordPrefix::SendPacket(
                    reinterpret_cast<SocketRecordPrefix*>(At<unsigned>(conn, 0x80)), hello.bytes + 8, 8, 0,
                    static_cast<unsigned char*>(conn) + 0x84, 0x10);
                if (sent == 8) {
                    At<unsigned>(conn, 0xe4) =
                        ::nfs::time::TickCount();
                    At<int>(conn, 0x5c) += 8;
                    At<int>(conn, 0x64) += 1;
                    if (At<unsigned>(hello.bytes, 0x8) >= 0x100u) {
                        At<unsigned>(conn, 0xbc) = 0u;
                    }
                } else {
                    At<int>(conn, 0xe0) = sent;
                }
            }

            // 0x008509A0
            if (At<int>(conn, 0x94) == 4 &&
                At<unsigned>(conn, 0xd0) != At<unsigned>(conn, 0xc8)) {
                static_cast<DatagramTransportPrefix*>(conn)->FlushSendWindow();
            }

            // 0x008509BD -- two minutes without a packet while sending.
            if (At<int>(conn, 0x94) == 4 &&
                now - At<unsigned>(conn, 0xe8) > 0x1d4c0u &&
                now - At<unsigned>(conn, 0xe4) < 0x7d0u) {
                static_cast<DatagramTransportPrefix*>(conn)->Shutdown();
            }

            // 0x008509F0..0x00850A44 -- state 3 on an IPv4 peer: packet type 5.
            if (At<int>(conn, 0x94) == 3 &&
                At<unsigned short>(conn, 0x84) == 2 &&
                now > At<unsigned>(conn, 0xe4) + 0x3e8u) {
                Record8505e0 refuse;
                At<unsigned>(refuse.bytes, 0x0) = 0u;
                At<unsigned>(refuse.bytes, 0x8) = 5u;
                At<unsigned>(refuse.bytes, 0xc) = At<unsigned>(conn, 0x98);
                static_cast<DatagramTransportPrefix*>(conn)->SendRecord(refuse.bytes);
            }

            // 0x00850A4B..0x00850A7E
            if (At<unsigned>(conn, 0xf4) == 0u &&
                now > At<unsigned>(conn, 0xec) + 0xfau) {
                At<unsigned>(conn, 0xec) = now;
                At<unsigned>(conn, 0xf4) = 4u;
            }

            // 0x00850A7E..0x00850AC6 -- the pending code goes to the callback,
            // once, with the depth at +0xF0 held up around it.
            if (At<int>(conn, 0xf0) == 0 && At<unsigned>(conn, 0xf4) != 0u) {
                const unsigned code = At<unsigned>(conn, 0xf4);
                At<int>(conn, 0xf0) += 1;
                Notify8505e0Fn* const notify = At<Notify8505e0Fn*>(conn, 0xf8);
                if (notify != nullptr) {
                    notify(conn, code);
                }
                At<int>(conn, 0xf0) -= 1;
                At<unsigned>(conn, 0xf4) = 0u;
                now = ::nfs::time::TickCount();
            }

            // 0x00850AC8..0x00850B1C -- an idle sending connection.
            if (At<int>(conn, 0x94) == 4 &&
                At<unsigned>(conn, 0xd0) == At<unsigned>(conn, 0xc8)) {
                const unsigned idle = now - At<unsigned>(conn, 0xe4);
                bool fire = false;
                if (idle > 0x64u &&
                    (At<unsigned>(conn, 0xb8) != At<unsigned>(conn, 0xb0) ||
                     At<unsigned>(conn, 0xc8) != At<unsigned>(conn, 0xcc))) {
                    fire = true;
                } else if (idle > 0x9c4u || At<int>(conn, 0xbc) >= 0x800) {
                    fire = true;
                }
                if (fire) {
                    At<unsigned>(conn, 0xbc) = 0u;
                    static_cast<DatagramTransportPrefix*>(conn)->RetrySendWindow();
                }
            }
        }
    }

    // 0x00850B35..0x00850C05 -- a type-5 refusal from an IPv4 peer: the
    // connection waiting in state 2 on that host takes the whole address. The
    // head is read once more after the loop (0x00850B30): the callbacks at
    // +0xF8 may have changed the list.
    void* const last = NFS_OBJ(bss_009C3CFC);
    if (incoming.header.length_00 >= 0 && incoming.header.sequence_bits_08 == 5 &&
        static_cast<unsigned short>(address[0]) == 2 && last != nullptr) {
        const unsigned id = incoming.header.id_bits_0C;
        for (void* conn = last; conn != nullptr; conn = At<void*>(conn, 0x7c)) {
            if (At<int>(conn, 0x94) == 2 &&
                At<unsigned short>(conn, 0x84) == 2 &&
                At<unsigned>(conn, 0x98) == id &&
                lastSocket == At<unsigned>(conn, 0x80) &&
                At<unsigned>(conn, 0x88) == address[1]) {
                ::nfs::StoreWord(conn, 0x84,
                                 static_cast<unsigned>(address[0]));
                At<unsigned>(conn, 0x88) = address[1];
                At<unsigned>(conn, 0x8c) = address[2];
                At<unsigned>(conn, 0x90) = address[3];
                break;
            }
        }
    }

    // 0x00850C09..0x00850CB8 -- the handshake named above opens its
    // connection: the address is taken, unless the connection already has a
    // host and it is another one, and the state goes to 4.
    if (matched != nullptr && incoming.header.length_00 == 0 &&
        At<unsigned>(matched, 0x98) == incoming.header.id_bits_0C &&
        (At<unsigned>(matched, 0x88) == 0u ||
         At<unsigned>(matched, 0x88) == address[1])) {
        At<unsigned>(matched, 0x84) = address[0];
        At<unsigned>(matched, 0x88) = address[1];
        At<unsigned>(matched, 0x8c) = address[2];
        At<unsigned>(matched, 0x90) = address[3];
        At<int>(matched, 0x94) = 4;
        static_cast<DatagramTransportPrefix*>(matched)->ReceiveControl(&incoming, address);
    }

    runtime::StackCookie::Check(cookie);
    return result;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x008505e0, nfs::net::PollSockets_8505e0);
NFS_DIAGNOSTIC_CODE(0x008505e0, nfs::net::PollSockets_8505e0);
