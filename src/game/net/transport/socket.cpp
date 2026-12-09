#include "game/net/transport/protocol_ascii.h"
#include "game/net/transport/ipv4_socket_address.h"
#include "game/net/transport/broadcast_registry.h"
#include "game/time/clock.h"
#include "game/memory/allocation/heap.h"
#include "game/net/transport/session_lock.h"
#include "game/net/transport/socketrecordprefix.h"
#include "game/string/byte_string.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
int PumpLocked_84e570(void* socket, int event, void* connection);
}  // namespace nfs::net



// The run of leaves between 0x0084A790 and 0x0084E860 -- the game's transport
// layer, the one that reaches Winsock and TAPI through the six-byte relays in
// 0x008620xx..0x008621xx.
//
// Three families share the stretch. The first is the socket wrapper: a session
// record whose socket lives at +0x18, whose family lives at +0x08 and whose
// error answers are folded from Winsock numbers down to a handful of small
// negatives by 0x0084A840. The second is the bookkeeping around it -- a
// critical section per record, a fixed table of cleanup callbacks at
// 0x009C3740, and the two lock records at 0x009C3718 and 0x009C3840. The third
// is the modem path: a connection record whose state word sits at +0x94, whose
// dialled number sits at +0x80 and whose TAPI line handle sits at +0x8C.
//
// Four habits of the originals decide how the bodies below are written.
//
// MSVC handed arguments out in registers wherever it felt like it. 0x0084A840
// reads eax and ecx and nothing off the stack; 0x0084D440 and 0x0084E1A0 read
// eax alone, 0x0084E150 reads eax and ecx, and of the ones still the game's
// 0x0084C580 takes both strings in eax and edx. regparm(3) with dummy
// arguments for the registers nobody fills is how those calls are spelled here.
// SocketRecordPrefix::Create owns the 0x0084A8C0 construction protocol.
// Where the registers a body wants are outside eax/edx/ecx -- esi and edi in
// 0x0084A7C0, 0x0084AF40, 0x0084D3E0 and three more -- there is no spelling at
// all, and those are the skips listed at the foot of this file.
//
// The /GS prologue -- the word at 0x00906980 stored into the frame and handed
// back to 0x007D6CB0 on the way out -- is dropped. It guards the original's
// own frame against its own overruns; nothing outside the frame observes it,
// and the checker at 0x007D6CB0 is ours already.
//
// `rep movs` and `rep stos` are written as those instructions rather than as
// loops: at -O3 a loop becomes a call to memcpy or memset and there is no C
// runtime standing beside the game.
//
// Where a callee of ours already has a jump standing at its first byte it is
// called by name. An OriginalAt onto an address we have replaced does not reach
// the original -- it comes straight back to us, and `make abi` says so.


namespace nfs::time {
// tick.cpp, cdecl, hooked onto 0x0084BCB0 there.
unsigned TickCount();
}  // namespace nfs::time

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

// `rep movsd` and the `rep movsb` tail, the pair the originals run. The two
// statements share the updated edi/esi, so the tail lands where the dwords
// stopped.
inline void MoveBytes(void* dst, const void* src, unsigned count) {
    unsigned dwords = count >> 2;
    unsigned tail = count & 3u;
    __asm__ volatile("rep movsl"
                     : "+D"(dst), "+S"(src), "+c"(dwords)
                     :
                     : "memory");
    __asm__ volatile("rep movsb"
                     : "+D"(dst), "+S"(src), "+c"(tail)
                     :
                     : "memory");
}

// `rep stosd`.
inline void FillDwords(void* dst, unsigned value, unsigned count) {
    __asm__ volatile("rep stosl"
                     : "+D"(dst), "+c"(count)
                     : "a"(value)
                     : "memory");
}

// The Winsock and TAPI relays, each a bare `jmp DWORD PTR ds:<import slot>`.
// The originals call the relay, not the slot, so the relay address is what
// stands here: the same constant make consts finds on the other side.
//
//   0x00862116 -> WSAGetLastError   0x00862164 -> shutdown
//   0x0086217C -> listen            0x00862182 -> accept
//   0x008621B2 -> gethostbyname     0x008620E6 -> lineClose
//   0x008620EC -> lineGetID

// The import slots the originals reach through directly, the way tick.cpp
// reaches GetTickCount.
using ExchangeFn = int NFS_STDCALL(void* target, int value);

constexpr unsigned kInitializeCriticalSection = 0x00890260u;
constexpr unsigned kDeleteCriticalSection = 0x008901fcu;
constexpr unsigned kInterlockedExchange = 0x00890268u;

// The cleanup table: pairs of (callback, context) at 0x009C3740 with the count
// at 0x009C3864.




// SessionLock::Acquire takes a recursive hold; null selects the global record.

// 0x0084E570, still the game's, cdecl.
using SendFn = int(void* socket, int flags, void* session);

// 0x007C97C0, still the game's, cdecl: the CRT's strchr.


}  // namespace

// 0x0084CA70. Hand out the whole record array of the object -- the run between
// +0x28 and +0x2C, in records of 0x1A4 bytes -- and stamp the sequence number
// at +0x4C into the caller's word.
//
// The caller is told nothing when the number it already holds is the current
// one. Note that the stamp is written through the pointer without a null test
// on the path where the pointer IS null: the original branches to the store,
// not past it.
//
// Two divisions by 0x1A4, and they differ in sign. The record count is signed;
// trimming the answer to what fits in `capacity` is UNSIGNED.
int CopyRecords_84ca70(void* object, unsigned* sequence, void* destination,
                       int capacity) {
    const unsigned stamp = At<unsigned>(object, 0x4c);
    if (sequence != nullptr && *sequence == stamp) {
        return 0;
    }
    *sequence = stamp;

    unsigned char* const begin = At<unsigned char*>(object, 0x28);
    unsigned char* const end = At<unsigned char*>(object, 0x2c);
    int bytes = static_cast<int>(end - begin) / 0x1a4 * 0x1a4;
    if (bytes > capacity) {
        bytes = static_cast<int>(static_cast<unsigned>(capacity) / 0x1a4u *
                                 0x1a4u);
    }
    if (destination != nullptr) {
        MoveBytes(destination, begin, static_cast<unsigned>(bytes));
    }
    return bytes;
}

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.

// 0x0084CD70. Walk the chain that hangs off +0x24 of the record and clear the
// word at +0x180 of the first link whose two names match, holding the record's
// lock the whole way.
//
// The two comparisons are not written the same way round: the first has the
// caller's string on the left and the link's field at +0x08 on the right, the
// second has the link's field at +0x28 on the left. 0x0084C580 stops on the
// LEFT string's terminator, so the order is the meaning and not a habit.
//
// A null name skips its half of the test, so two nulls hit the first link.
// The answer is 0 when a link was found and -1 when the chain ran out.
int BroadcastRegistry::ClearEntry(BroadcastRegistry* record, const char* first,
                                  const char* second) {
    // The shared SessionLock protocol preserves the original blocking record.
    ::nfs::net::SessionLock::Acquire(record);

    void* link = At<void*>(record, 0x24);
    while (link != nullptr) {
        bool matched = true;
        if (first != nullptr &&
            ::nfs::net::ProtocolAscii::CompareNoCase(first,
                                               &At<char>(link, 0x8)) != 0) {
            matched = false;
        }
        if (matched) {
            if (second == nullptr ||
                ::nfs::net::ProtocolAscii::CompareNoCase(&At<char>(link,
                                                                      0x28),
                                                   second) == 0) {
                At<unsigned>(link, 0x180) = 0u;
                break;
            }
        }
        link = At<void*>(link, 0x1a0);
    }

    ::nfs::net::SessionLock::Release(record);
    return link != nullptr ? 0 : -1;
}

// 0x0084E150. Ten bytes with nothing on the stack: the value in eax goes to
// both +0x80 and +0x48 of the object in ecx. edx is the register nobody fills.
void NFS_REGPARM3 StoreSocket_84e150(unsigned value, unsigned /*edx*/,
                                     void* session) {
    At<unsigned>(session, 0x80) = value;
    At<unsigned>(session, 0x48) = value;
}

// 0x0084E1A0. The object arrives in eax. A session sitting in state 4 clears
// its counter at +0x98 and moves on to 5; any other state is left alone. The
// answer is a deliberate zero.
int NFS_REGPARM3 Step_84e1a0(void* session) {
    if (At<int>(session, 0x94) == 4) {
        At<int>(session, 0x98) = 0;
        At<int>(session, 0x94) = 5;
    }
    return 0;
}

// 0x0084E5B0. Tear a session down and give the three blocks back. State 4 is
// moved on to 5 first, exactly as 0x0084E1A0 does it, and the socket at +0x80
// is dropped through 0x0084AF40 -- the game's still, and it must stay the
// game's: shapes8.cpp reaches it by address.
//
// The lock at +0x1EC is closed through 0x0084BCF0, which is ours, so it is
// called by name.
void Destroy_84e5b0(void* session) {
    if (At<int>(session, 0x94) == 4) {
        At<int>(session, 0x98) = 0;
        At<int>(session, 0x94) = 5;
    }
    void* const socket = At<void*>(session, 0x80);
    if (socket != nullptr) {
        SocketRecordPrefix::Close(reinterpret_cast<SocketRecordPrefix*>(socket));
        At<unsigned>(session, 0x80) = 0u;
        At<unsigned>(session, 0x48) = 0u;
    }
    SessionLock::Destroy(&At<char>(session, 0x1ec));
    ::nfs::memory::HeapFree(At<void*>(session, 0xb0));
    ::nfs::memory::HeapFree(At<void*>(session, 0xcc));
    ::nfs::memory::HeapFree(session);
}

// 0x0084E630. Put the callback context at +0x218 and raise bit one of the flag
// word at +0x214.
void StoreCallback_84e630(void* session, void* context) {
    At<void*>(session, 0x218) = context;
    At<unsigned>(session, 0x214) |= 2u;
}

// 0x0084E670 and 0x0084E6C0, the same body twice: put the session back to
// state 1 and let go of its socket.
//
// State 3 forgets the socket without dropping it -- it was never the session's
// to drop -- and every other state drops whatever is at +0x80 through
// 0x0084AF40. The two stores are written on both paths because the original
// writes them on both.
int Reset_84e670(void* session) {
    if (At<int>(session, 0x94) == 3) {
        ::nfs::StoreWord<unsigned>(session, 0x80, 0u);
        At<unsigned>(session, 0x48) = 0u;
    }
    void* const socket = At<void*>(session, 0x80);
    if (socket != nullptr) {
        SocketRecordPrefix::Close(reinterpret_cast<SocketRecordPrefix*>(socket));
        At<unsigned>(session, 0x80) = 0u;
        At<unsigned>(session, 0x48) = 0u;
    }
    At<int>(session, 0x94) = 1;
    return 0;
}

// 0x0084E710. The socket session's state as the layer above counts it -- the
// same shape as 0x0084DEA0 over a different set: 2 and 3 are 2, 1 and 5 are 1,
// 4 is 3 and everything else is 4.
int State_84e710(void* session) {
    const int state = At<int>(session, 0x94);
    if (state == 2 || state == 3) {
        return 2;
    }
    if (state == 1 || state == 5) {
        return 1;
    }
    return state != 4 ? 4 : 3;
}

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.

// 0x0084E760. Put one message into the ring at +0xCC and hand it to the wire.
//
// The ring is described by four words: the slot stride at +0xBC, the ring size
// in bytes at +0xC0, the write offset at +0xC4 and the read offset at +0xC8.
// The write cursor is the offset of the NEXT slot, so the ring is full when it
// has come round to the read offset, and a full ring is refused with 0. A
// payload longer than the stride less six -- the two-byte length and the
// four-byte stamp that go in front of it -- is refused with -6.
//
// A payload of zero length asks a question instead of writing: how many free
// slots are left, which is the gap from the write cursor to the read one
// divided by the stride, plus one.
//
// Every division here is SIGNED: `cdq` before each `idiv`.
int Push_84e760(void* session, const void* payload, int length) {
    if (At<int>(session, 0x94) != 4) {
        return -2;
    }
    const int stride = At<int>(session, 0xbc);
    const int write = At<int>(session, 0xc4);
    const int size = At<int>(session, 0xc0);
    const int read = At<int>(session, 0xc8);

    if ((write + stride) % size == read) {
        return 0;
    }
    if (length > stride - 8) {
        return -6;
    }
    if (length == 0) {
        return ((size - read + write) % size) / stride + 1;
    }

    unsigned char* const slot = At<unsigned char*>(session, 0xcc) + write;
    *reinterpret_cast<unsigned short*>(slot + 4) =
        static_cast<unsigned short>(length);
    MoveBytes(slot + 6, payload, static_cast<unsigned>(length));
    *reinterpret_cast<unsigned*>(slot) = ::nfs::time::TickCount();

    At<int>(session, 0xc4) =
        (At<int>(session, 0xbc) + At<int>(session, 0xc4)) %
        At<int>(session, 0xc0);
    ::nfs::Named<SendFn>(&::nfs::net::PumpLocked_84e570)(At<void*>(session, 0x80), 0, session);

    const int now_size = At<int>(session, 0xc0);
    const int now_read = At<int>(session, 0xc8);
    const int now_write = At<int>(session, 0xc4);
    const int left =
        ((now_size - now_read + now_write) % now_size) / At<int>(session, 0xbc);
    return left > 0 ? left : 1;
}

// Not taken, and why.
//
// 0x0084A7C0 reads eax and esi without writing either: the record comes in one
// and the answer buffer in the other. esi is outside every convention we can
// spell -- regparm(3) reaches eax, edx and ecx and no further.
//
// 0x0084AF70 hands its own esi through to 0x0084A9A0, which reads esi without
// writing it. Same wall.
//
// 0x0084BC00 assembles a hex dump into two stack areas at offsets the compiler
// picked -- the header goes 0x10 bytes into the frame and the body 0x20 bytes
// in, with a cursor walking between them -- and then returns without handing
// the text anywhere. Nothing calls it and nothing reads what it writes; the
// layout cannot be reproduced from C without guessing at it.
//
// 0x0084C5C0 takes its object in edx alone, opens 0x180 bytes of frame aligned
// with `and esp,-8`, and hands six arguments to 0x0084B110 out of it.
//
// 0x0084D3E0 reads esi and edi without writing them and passes both on.
//
// 0x0084D4E0 reads esi without writing it -- the string it copies into the
// TAPI call is whatever the caller left there.
//
// 0x0084E090 reads esi without writing it: the session is in the register.
//
// 0x0084E160 does the same -- every one of its seven stores is against esi.

}  // namespace nfs::net

NFS_BIND_CODE(0x0084ca70, nfs::net::CopyRecords_84ca70);
NFS_DIAGNOSTIC_CODE(0x0084ca70, nfs::net::CopyRecords_84ca70);
NFS_BIND_CODE(0x0084cd70, nfs::net::BroadcastRegistry::ClearEntry);
NFS_DIAGNOSTIC_CODE(0x0084cd70, nfs::net::BroadcastRegistry::ClearEntry);
NFS_BIND_CODE(0x0084e150, nfs::net::StoreSocket_84e150);
NFS_DIAGNOSTIC_CODE(0x0084e150, nfs::net::StoreSocket_84e150);
NFS_BIND_CODE(0x0084e1a0, nfs::net::Step_84e1a0);
NFS_DIAGNOSTIC_CODE(0x0084e1a0, nfs::net::Step_84e1a0);
NFS_BIND_CODE(0x0084e5b0, nfs::net::Destroy_84e5b0);
NFS_DIAGNOSTIC_CODE(0x0084e5b0, nfs::net::Destroy_84e5b0);
NFS_BIND_CODE(0x0084e630, nfs::net::StoreCallback_84e630);
NFS_DIAGNOSTIC_CODE(0x0084e630, nfs::net::StoreCallback_84e630);
NFS_BIND_CODE(0x0084e670, nfs::net::Reset_84e670);
NFS_DIAGNOSTIC_CODE(0x0084e670, nfs::net::Reset_84e670);
NFS_BIND_CODE(0x0084e6c0, nfs::net::Reset_84e670);
NFS_DIAGNOSTIC_CODE(0x0084e6c0, nfs::net::Reset_84e670);
NFS_BIND_CODE(0x0084e710, nfs::net::State_84e710);
NFS_DIAGNOSTIC_CODE(0x0084e710, nfs::net::State_84e710);
NFS_BIND_CODE(0x0084e760, nfs::net::Push_84e760);
NFS_DIAGNOSTIC_CODE(0x0084e760, nfs::net::Push_84e760);
