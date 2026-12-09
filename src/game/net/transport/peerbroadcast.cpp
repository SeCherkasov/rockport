#include "game/net/link/reporting_runtime.h"
#include "game/net/sessions/session_peer_table.h"
#include "game/net/sessions/session_ring_owner.h"
#include "game/net/legacy/bitstreamrecord.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
int NFS_THISCALL Publish_78b090(void* , void* sink, const void* record, int length, int flag);
void* NFS_THISCALL Entry_78c380(void* self, int index);
}  // namespace nfs::net
namespace nfs::sweep13 {
}  // namespace nfs::sweep13



// 0x0079FEB0 and 0x0079FF50 -- hand one packet to every peer of the table at
// 0x009B4250, and the same with one peer left out.
//
// The table is three entries of 0x1C bytes: the walk starts at 0x009B4250 and
// stops when the cursor reaches 0x009B42A4, which is 0x54 bytes on, and the
// only field either body reads is the identifier at +0x04. The two bodies are
// otherwise the same code; 0x0079FEB0 carries one more argument and one more
// refusal built on it.

namespace nfs::net {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

constexpr unsigned kPeerStride = kSessionPeerStride;

// 0x0079F090 -- the band's singleton, built on first use and answered by
// address. It takes NOTHING: `ReportingRuntime::Global()` in
// src/game/net/legacy/getsingletongetsingleton.cpp reads no argument at all. The `push
// eax` in front of its call belongs to the call after it -- MSVC putting the
// only argument of 0x0078C380 down early -- which is why no `add esp` separates
// the two and why 0x0078C380's `ret 0x4` accounts for the word. Ours, so
// `CodeAt`.
using SingletonFn = void*();

// 0x0078C380 -- the entry that singleton holds under an identifier. thiscall:
// the singleton in ecx, the identifier the one stack word. Ours:
// nfs::net::Entry_78c380.
using EntryFn = void* NFS_THISCALL(void* self, int index);

// 0x0078B090 -- wrap a record in a frame and publish it. thiscall with four
// stack words and a `ret 0x10`; ecx is dead in the body and the original still
// loads it, with the address just past the end of the peer table. Ours:
// nfs::net::Publish_78b090.
using PublishFn = int NFS_THISCALL(void* unusedEcx, void* sink,
                                   const void* record, int length, int flag);

// The length in bytes of a packet whose bit count sits at +0x400.
//
// The original spells this out rather than calling a rounding helper, and
// every step of the spelling matters:
//
//   fild  DWORD PTR [ebx+0x400]   the bit count, widened exactly
//   fmul  DWORD PTR ds:0x890F14   times 0.125, which is exact in binary
//   fst   DWORD PTR [esp+0x10]    stored NARROW and kept WIDE on the stack
//   call  0x007C4B80              _ftol: pops the wide value, truncates
//   fild  DWORD PTR [esp+0x14]    the truncated integer back on the stack
//   fcom  DWORD PTR [esp+0x10]    against the NARROW copy, not the wide one
//   fadd  DWORD PTR ds:0x89096C   one, when the truncation lost something
//
// That is a ceiling, and it is written with `fst` rather than `fstp` on
// purpose: one value lives in two widths at once, and the comparison is made
// against the narrow one. The slots are `volatile` here for the same reason
// the original needs memory -- at -O3 GCC would otherwise keep the value in a
// register at full width and the comparison would be made against something
// the original never produced.
//
// The branch reads `test ah,0x5; jp` over `fcom`, and the pair has to be taken
// apart rather than guessed. Mask 0x5 takes C0 and C2, so the branch goes by
// parity: "less" sets C0 alone and is odd, "greater" and "equal" set neither
// and are even, "unordered" sets both and is even. `jp` therefore carries
// greater, equal AND unordered past the `fadd`, and only a strictly smaller
// truncation adds the one. In C++ that is exactly `back < narrow`, which is
// false on a NaN of either side -- no negation anywhere, which is what would
// have got it wrong.
//
// What is not reproduced is the two calls to 0x007C4B80. A value on the
// coprocessor stack cannot be handed across a call in C++, so the conversions
// are written as conversions and `make calls` sees two calls fewer on our side
// than on the original's. The arithmetic is the same to the bit: 0.125 is
// exact, so the product is exact whenever the bit count is, and the truncation
// and the comparison decide the same way.
int PacketBytes(void* packet) {
    const long double scaled =
        static_cast<long double>(static_cast<const BitStreamRecord*>(packet)->field_400) * 0.125f;

    volatile float narrowSlot = static_cast<float>(scaled);
    const float narrow = narrowSlot;

    volatile int truncatedSlot = static_cast<int>(scaled);
    long double back = static_cast<long double>(truncatedSlot);

    if (back < narrow) {
        back += 1.0f;
    }
    return static_cast<int>(back);
}

// The body both bodies share. `skip` is the identifier to leave out, and
// `useSkip` says whether there is one at all -- 0x0079FF50 has no such
// argument and makes no such test.
void Broadcast(void* packet, int flag, int skip, bool useSkip) {
    const unsigned first = SessionPeerTableAddress();
    const unsigned end = first + kSessionPeerTableSize;
    for (unsigned cursor = first; cursor != end; cursor += kPeerStride) {
        void* const entry = reinterpret_cast<void*>(cursor);

        const int identifier = At<int>(entry, 0x04);
        if (identifier == -1) {
            continue;
        }
        // `test edi,edi; je` over a cursor that starts at a literal and only
        // grows: it can never be zero. The test is the original's and it is
        // dead there too; it is written out because leaving it out would make
        // the reading of this loop disagree with the disassembly, not because
        // anything reaches it.
        if (entry == nullptr) {
            continue;
        }
        if (useSkip && identifier == skip) {
            continue;
        }

        void* const peer = ::nfs::Named<EntryFn>(&::nfs::net::Entry_78c380)(
            ::nfs::net::ReportingRuntime::Global(), identifier);
        if (peer == nullptr) {
            continue;
        }

        // Only peers in state 3 are published to, and the test is on equality
        // rather than on a range: `cmp DWORD PTR [esi+0x88],0x3; jne`.
        if (At<int>(peer, 0x88) != 3) {
            continue;
        }

        ::nfs::Named<PublishFn>(&::nfs::net::Publish_78b090)(
            reinterpret_cast<void*>(SessionRingOwner::GlobalAddress()),
            At<void*>(peer, 0x9c),
            packet, PacketBytes(packet), flag);
    }
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x0079FEB0 -- hand the packet to every peer but one.
//
// cdecl, four stack words, `ret` bare, nothing returned; the callers confirm
// the count with `add esp,0x10` (0x007A0650 and five more). Three of the four
// are read and the second is not: ebx takes [esp+0x18] behind one push, which
// is the third word; ebp takes [esp+0x20] behind two, the fourth; and
// [esp+0x1c] is read behind four, which is the first. An argument nobody reads
// is invisible from inside the body and harmless under cdecl, so it is spelled
// out here and left alone.
void BroadcastExcept_79feb0(int except, int /*unused*/, void* packet,
                            int flag) {
    Broadcast(packet, flag, except, true);
}

// ---------------------------------------------------------------------------
// 0x0079FF50 -- hand the packet to every peer.
//
// cdecl, three stack words, `ret` bare, nothing returned; 0x0079FFF0 and six
// more confirm the count with `add esp,0xc`. Again the first word is never
// read: ebx takes [esp+0x14] behind one push, the second word, and ebp takes
// [esp+0x1c] behind two, the third.
//
// The only difference from the body above is the missing refusal. Everything
// else -- the walk, the state test, the ceiling, the publish -- is the same
// instruction for instruction.
void Broadcast_79ff50(int /*unused*/, void* packet, int flag) {
    Broadcast(packet, flag, 0, false);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0079feb0, nfs::net::BroadcastExcept_79feb0);
NFS_DIAGNOSTIC_CODE(0x0079feb0, nfs::net::BroadcastExcept_79feb0);
NFS_BIND_CODE(0x0079ff50, nfs::net::Broadcast_79ff50);
NFS_DIAGNOSTIC_CODE(0x0079ff50, nfs::net::Broadcast_79ff50);
