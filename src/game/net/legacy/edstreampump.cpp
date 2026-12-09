#include "game/net/transport/transport_record_reader.h"
#include "game/net/transport/network_word_order.h"
#include "game/net/transport/stream_cipher_pair.h"
#include "game/net/transport/transport_stream.h"
#include "game/time/clock.h"
#include "game/memory/allocation/heap.h"
#include "game/memory/allocation/network_heap.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
}  // namespace nfs::net
namespace nfs::sweep49 {
}  // namespace nfs::sweep49



// 0x00851C50 -- one turn of the TCP-side connection record's state machine.
//
// The record is the one src/game/net/legacy/endpoints.cpp already spells out for
// 0x008519E0 and 0x00852400: +0x00 the connection object, +0x04 sixteen bytes
// of peer sockaddr (its port at +0x06 and its address at +0x08 in network
// order), +0x14 and +0x18 the local address and port this side actually got,
// +0x1C the host text, +0x5C the state word, +0x60 a deadline in ticks, +0x64
// and +0x68 the length and the sent count of the outbound buffer at +0x70,
// +0x74 and +0x78 the same pair for the inbound buffer at +0x7C, +0x80 twelve
// bytes of header read in place, +0x8C the secure flag and +0xE4 the cipher.
//
// The states are the ones 0x008519E0 answers with under 'stat': 1 a listening
// socket waiting to be accepted on, 2 a connection being made, 3 open, 4 idle.
//
// cdecl, bare `ret`, one stack argument -- [esp+0x20] once the four
// callee-saved registers are down, and nothing further up the frame is read.
// void: neither 0x008521B0, 0x008522C2 nor 0x00849628 reads eax after the
// call, and the epilogue at 0x00852197 sets it to nothing. The declaration in
// endpoints.cpp said `int` while the address was still the game's; it is
// corrected there with this hook.
//
// What one turn does, in the order the original does it:
//
//   * an open state with no connection object left is turned into the idle
//     state, with the twelve byte "closed" header planted in the inbound
//     buffer so the readers above see an end rather than nothing. The first
//     of the two plantings writes 0xFF over the first four bytes and 0xFE over
//     the next four; the second writes 0xFF over all eight. That difference is
//     the original's and is kept;
//   * an idle state with something still to send goes back to connecting, with
//     the deadline cleared so the next turn reconnects at once;
//   * state one accepts. The accepted object replaces the listener, which is
//     closed;
//   * state two reconnects when the deadline has passed -- a fresh object,
//     0x00859C90 pointed at the host text, a deadline thirty seconds out and
//     the cipher reset -- then asks the object for 'stat' and, once that is
//     positive, tells it the peer address ('peer', only when none is known)
//     and reads back the local one ('bind'). Then it too plants the header
//     and goes to state three;
//   * every state then pumps: whatever is left of the outbound buffer goes
//     out, and the inbound side reads the twelve byte header, takes the body
//     length out of its last four bytes big-endian, allocates length+1 for it
//     and reads the body. A completed body is deciphered from +0x0C on,
//     checked, and its length replaced by the plaintext length.
//
// A body length outside 0x0C..0x8000 and any read or write that refuses are
// the same answer: close the object and leave the record with none. That is
// the only way the record loses its connection here.
//
// The security cookie of the original (0x00906980, checked through 0x007D6CB0)
// is MSVC 7.1's /GS check and is not reproduced; see the note in
// src/game/net/legacy/endpoints.cpp.


namespace nfs::net {
void* AcceptIntoRecord_859bc0(void** listener, int refuse, void* address,
                              unsigned* length);
}  // namespace nfs::net

namespace nfs::sweep49 {
int Payload_85ac40(const void* self, int length);
}  // namespace nfs::sweep49

namespace nfs::time {
unsigned TickCount();
}  // namespace nfs::time

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// Not ours yet. 0x00859BA0 closes a connection object and gives it back,
// 0x00859B60 makes an empty one, 0x00859E60 turns its poll once, 0x0085A9D0
// resets the cipher, 0x0085AB60 runs the stream over a run of bytes and
// 0x0085AB90 checks the digest. All six are cdecl -- every call site cleans
// its own arguments.
using ResetFn = unsigned (void*, void*);
using CryptFn = void(void*, void*, int);

// The twelve byte header the record plants for itself when there is no
// connection to read one from: `head` over the first four bytes, `tail` over
// the next four, three zeros, and the length 0x0C. The two plantings differ
// only in `tail`, and only because the original writes 0xFE in the first and
// 0xFF in the second.
void PlantHeader(void* record, unsigned char head, unsigned char tail) {
    At<int>(record, 0x74) = 0xc;
    At<int>(record, 0x78) = 0xc;
    unsigned char* const buffer =
        static_cast<unsigned char*>(::nfs::memory::AllocateNetworkBlock(0xdu));
    At<unsigned char*>(record, 0x7c) = buffer;
    buffer[3] = head;
    buffer[2] = head;
    buffer[1] = head;
    buffer[0] = head;
    buffer[7] = tail;
    buffer[6] = tail;
    buffer[5] = tail;
    buffer[4] = tail;
    buffer[10] = 0;
    buffer[9] = 0;
    buffer[8] = 0;
    buffer[11] = 0xc;
}

void DropInbound(void* record) {
    unsigned char* const stale = At<unsigned char*>(record, 0x7c);
    if (stale != nullptr) {
        ::nfs::memory::HeapFree(stale);
    }
}

// Every refusal in the pump ends the same way: the object goes back and the
// record is left with none.
void LoseConnection(void* record) {
    TransportStream::Destroy(At<void*>(record, 0x00));
    At<void*>(record, 0x00) = nullptr;
}

// The outbound buffer is given back only when it has been sent whole. Both
// sites test the pointer and the two counters in that order.
void ReleaseSentOutbound(void* record) {
    unsigned char* const pending = At<unsigned char*>(record, 0x70);
    if (pending == nullptr) {
        return;
    }
    if (At<int>(record, 0x68) != At<int>(record, 0x64)) {
        return;
    }
    ::nfs::memory::HeapFree(pending);
    At<unsigned char*>(record, 0x70) = nullptr;
}

}  // namespace

// ------------------------------------------------------------ connection --

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.

void Pump_851c50(void* record) {
    // An open state that has lost its object: plant the closed header and go
    // idle. 0x00851C71.
    if (At<int>(record, 0x5c) == 3 && At<void*>(record, 0x00) == nullptr) {
        DropInbound(record);
        PlantHeader(record, 0xff, 0xfe);
        At<int>(record, 0x5c) = 4;
    }

    // Idle with something still queued: connect again, and at once.
    if (At<int>(record, 0x5c) == 4 && At<unsigned char*>(record, 0x70) != nullptr) {
        At<int>(record, 0x5c) = 2;
        At<unsigned>(record, 0x60) = 0u;
    }

    if (At<int>(record, 0x5c) == 1) {
        unsigned char peer[16];
        unsigned length = 0x10u;
        void* const accepted = net::AcceptIntoRecord_859bc0(
            static_cast<void**>(At<void*>(record, 0x00)), 0, peer, &length);
        if (accepted == nullptr) {
            return;
        }
        TransportStream::Destroy(At<void*>(record, 0x00));
        At<void*>(record, 0x00) = accepted;
        At<int>(record, 0x5c) = 3;
        At<int>(record, 0x68) = 0;
        DropInbound(record);
        PlantHeader(record, 0xff, 0xff);
    }

    if (At<int>(record, 0x5c) == 2) {
        if (::nfs::time::TickCount() > At<unsigned>(record, 0x60)) {
            void* stale = At<void*>(record, 0x00);
            if (stale != nullptr) {
                TransportStream::Destroy(stale);
            }
            stale = TransportStream::Create();
            At<void*>(record, 0x00) = stale;
            if (stale == nullptr) {
                return;
            }

            const unsigned short port =
                NetworkWordOrder::Reverse16(At<unsigned short>(
                    record, 0x06));
            const unsigned address =
                NetworkWordOrder::Reverse32(At<unsigned>(record,
                                                                    0x08));
            const int secure = At<unsigned short>(record, 0x8c) != 0 ? 1 : 0;
            if (TransportStream::Open(
                    At<void*>(record, 0x00), secure,
                    &At<const char>(record, 0x1c), address, port) < 0) {
                return;
            }

            At<unsigned>(record,
                         0x60) = ::nfs::time::TickCount() + 0x7530u;
            StreamCipherPair::Initialize(
                &At<unsigned char>(record, 0xe4), nullptr);
        }

        if (At<void*>(record, 0x00) == nullptr) {
            return;
        }
        TransportStream::Service(At<void*>(record, 0x00));
        if (TransportStream::Query(At<void*>(record, 0x00),
                                              0x73746174u, nullptr, 0) <= 0) {
            return;  // 'stat'
        }

        if (At<unsigned>(record, 0x08) == 0u) {
            TransportStream::Query(At<void*>(record, 0x00),
                                              0x70656572u,
                                              &At<unsigned char>(record, 0x04),
                                              0x10);  // 'peer'
        }

        unsigned char bound[16];
        if (TransportStream::Query(At<void*>(record, 0x00),
                                              0x62696e64u, bound, 0x10) == 0) {
            // The original reads the two fields as a dword and a word off the
            // buffer; assembled from the bytes they are the same numbers, and
            // the buffer stays one type throughout.
            const unsigned raw = static_cast<unsigned>(bound[4]) |
                                 (static_cast<unsigned>(bound[5]) << 8) |
                                 (static_cast<unsigned>(bound[6]) << 16) |
                                 (static_cast<unsigned>(bound[7]) << 24);
            At<unsigned>(record,
                         0x14) = NetworkWordOrder::Reverse32(raw);
            const unsigned short rawPort =
                static_cast<unsigned short>(static_cast<unsigned>(bound[2]) |
                                            (static_cast<unsigned>(bound[3])
                                             << 8));
            At<unsigned>(record,
                         0x18) = NetworkWordOrder::Reverse16(rawPort);
        }

        At<int>(record, 0x5c) = 3;
        At<int>(record, 0x68) = 0;
        DropInbound(record);
        PlantHeader(record, 0xff, 0xff);
    }

    if (At<void*>(record, 0x00) == nullptr) {
        return;
    }
    TransportStream::Service(At<void*>(record, 0x00));

    unsigned char* const outbound = At<unsigned char*>(record, 0x70);
    if (outbound != nullptr && At<int>(record, 0x68) != At<int>(record, 0x64)) {
        const int sent = At<int>(record, 0x68);
        const int written = TransportStream::Write(
            At<void*>(record, 0x00),
            reinterpret_cast<const char*>(outbound + sent),
            At<int>(record, 0x64) - sent);
        if (written < 0) {
            LoseConnection(record);
            return;
        }
        if (written > 0) {
            At<int>(record, 0x68) += written;
        }
        if (At<int>(record, 0x68) == At<int>(record, 0x64)) {
            ::nfs::memory::HeapFree(At<unsigned char*>(record,
                                                                   0x70));
            At<unsigned char*>(record, 0x70) = nullptr;
        }
    }

    // No body buffer yet: the twelve byte header goes into the record itself.
    if (At<unsigned char*>(record, 0x7c) == nullptr) {
        if (At<int>(record, 0x74) == At<int>(record, 0x78)) {
            At<int>(record, 0x74) = 0xc;
            At<int>(record, 0x78) = 0;
        }
        const int got = At<int>(record, 0x78);
        const int read = TransportStream::Read(
            At<void*>(record, 0x00),
            reinterpret_cast<char*>(&At<unsigned char>(record, 0x80) + got),
            At<int>(record, 0x74) - got);
        if (read < 0) {
            LoseConnection(record);
            return;
        }
        if (read > 0) {
            At<int>(record, 0x78) += read;
        }
        if (At<int>(record, 0x78) == At<int>(record, 0x74)) {
            unsigned char* const header = &At<unsigned char>(record, 0x80);
            ::nfs::CodeAt<CryptFn>(0x0085ab60u)(
                &At<unsigned char>(record, 0xe4), header, 0xc);

            const int length =
                static_cast<int>((static_cast<unsigned>(header[8]) << 24) |
                                 (static_cast<unsigned>(header[9]) << 16) |
                                 (static_cast<unsigned>(header[10]) << 8) |
                                 static_cast<unsigned>(header[11]));
            At<int>(record, 0x74) = length;
            if (length < 0xc || length > 0x8000) {
                LoseConnection(record);
                return;
            }

            unsigned char* const body = static_cast<unsigned char*>(
                ::nfs::memory::AllocateNetworkBlock(static_cast<unsigned>(length) + 1u));
            At<unsigned char*>(record, 0x7c) = body;
            if (body == nullptr) {
                LoseConnection(record);
                return;
            }
            ::nfs::CopyBlock(body, header,
                             static_cast<unsigned>(At<int>(record, 0x78)));

            if (At<int>(record, 0x78) == At<int>(record, 0x74)) {
                ReleaseSentOutbound(record);
            }
        }
    }

    if (At<unsigned char*>(record, 0x7c) == nullptr) {
        return;
    }
    {
        const int got = At<int>(record, 0x78);
        if (got >= At<int>(record, 0x74)) {
            return;
        }
        const int read = TransportStream::Read(
            At<void*>(record, 0x00),
            reinterpret_cast<char*>(At<unsigned char*>(record, 0x7c) + got),
            At<int>(record, 0x74) - got);
        if (read < 0) {
            LoseConnection(record);
            return;
        }
        if (read > 0) {
            At<int>(record, 0x78) += read;
        }
    }

    if (At<int>(record, 0x78) == At<int>(record, 0x74)) {
        unsigned char* const cipher = &At<unsigned char>(record, 0xe4);
        ::nfs::CodeAt<CryptFn>(0x0085ab60u)(
            cipher, At<unsigned char*>(record, 0x7c) + 0xc,
            At<int>(record, 0x78) - 0xc);
        if (TransportRecordReader::CheckTrailer(
                reinterpret_cast<void**>(cipher), At<unsigned char*>(record, 0x7c),
                At<int>(record, 0x74)) < 0) {
            LoseConnection(record);
            return;
        }
        const int plain = sweep49::Payload_85ac40(cipher, At<int>(record, 0x74));
        At<int>(record, 0x78) = plain;
        At<int>(record, 0x74) = plain;
    }

    if (At<int>(record, 0x78) == At<int>(record, 0x74)) {
        ReleaseSentOutbound(record);
    }
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00851c50, nfs::net::Pump_851c50);
NFS_DIAGNOSTIC_CODE(0x00851c50, nfs::net::Pump_851c50);
