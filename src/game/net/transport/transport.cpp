#include "game/net/containers/filtered_list.h"
#include "game/runtime/security_cookie_storage.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "game/net/transport/broadcast_registry.h"
#include "game/net/parameters/parameter_value_reader.h"
#include "game/memory/allocation/network_heap.h"
#include "game/net/parameters/parameter_lookup.h"
#include "game/memory/allocation/heap.h"
#include "game/string/byte_string.h"
#include "platform/clock.h"
#include "game/net/transport/sessiontransportconfigprefix.h"
#include "game/net/transport/session_message_names.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// The plain leaves of the networking library that sits at the top of the
// image, 0x0083CD40 through 0x0083F840.
//
// Three unrelated neighbourhoods share the file because they share a shape:
// every body here is reached by a plain `call`, reads its arguments off the
// stack (or, twice, out of a single register MSVC handed it), and ends on a
// bare `ret`. The first neighbourhood answers questions about the transport
// and posts messages about it; the second is the UTF-8 codec the library
// carries with it -- measure, encode, decode, sanitise; the third keeps the
// pool of pending records that the transport hands out.
//
// A large part of the surrounding cluster is deliberately absent. The message
// poster at 0x0083D010 takes two of its arguments in esi and edi, outside any
// convention this compiler can express, and six of its callers here fall with
// it; a further handful read esi or ebx themselves. Those are listed one by
// one beside the bodies they would have joined.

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

using SleepFn = void NFS_STDCALL(unsigned);

// A word-wide fill written out with a barrier in the loop, because at -O3 the
// plain form turns into a call to a memset that is not there beside the game.
__attribute__((noinline))
__attribute__((optimize("no-tree-loop-distribute-patterns")))
void ZeroWords(void* base, unsigned count) {
    unsigned* out = static_cast<unsigned*>(base);
    while (count != 0u) {
        *out = 0u;
        ++out;
        --count;
        __asm__("" : "+r"(out));
    }
}

// The equality half of the inlined strcmp the original carries; only the
// zero answer is ever looked at, so only the zero answer is reproduced.
__attribute__((optimize("no-tree-loop-distribute-patterns", "no-optimize-strlen")))
bool SameText(const char* first, const char* second) {
    while (*first == *second) {
        if (*first == '\0') {
            return true;
        }
        ++first;
        ++second;
        __asm__("" : "+r"(first), "+r"(second));
    }
    return false;
}

}  // namespace

// 0x0083CE90 -- the library's own name for KERNEL32!Sleep, reached through the
// game's import slot rather than through a header, so that make consts sees
// the same address on both sides.
// 0x0083CEA0 -- clear the state word and the leading byte of the name. The one
// argument arrives in eax and nowhere else, which is regparm and not cdecl.
// Nothing in the image calls it or takes its address; it is one of the
// unreferenced bodies the linker kept from this library's objects.
void NFS_REGPARM3 ClearState_83cea0(void* self) {
    At<unsigned>(self, 0x28) = 0u;
    At<unsigned char>(self, 0x2c) = 0u;
}

// 0x0083CF00 -- read the MESG field out of the message this object holds and
// answer which of the six names at 0x0090D318 it is, or -1.
//
// this arrives in ecx and there is nothing on the stack, so the original ends
// on a bare `ret` and so does thiscall with no stack arguments. The value is
// decoded into sixteen bytes; the fallback handed to the decoder is the
// library's empty string at 0x00890978.
int NFS_THISCALL MessageKind_83cf00(void* self) {
    char value[0x10];

    ::nfs::net::ParameterValueReader::Read(
        ::nfs::net::ParameterLookup::Find(
            reinterpret_cast<const char*>(self),
            reinterpret_cast<const char*>(NFS_AT(rdata_008C67FC))),
        value, 0x10, reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)));

    const auto* const names = ::nfs::Opaque(&SessionMessageNames()[0]);
    int index = 0;
    while (index < kSessionMessageNameCount) {
        if (SameText(value, names[index])) {
            ::nfs::runtime::StackCookie::CheckNative(::nfs::runtime::SecurityCookieWord());
            return index;
        }
        ++index;
    }

    ::nfs::runtime::StackCookie::CheckNative(::nfs::runtime::SecurityCookieWord());
    return -1;
}

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.

// 0x0083E360 -- find the record by its address and take it out of the pool.
// A record that is not in the pool answers with the count itself, and the
// remover refuses that index, so a stranger is a no-op and not a corruption.
__attribute__((optimize("no-tree-loop-distribute-patterns")))
unsigned FilteredList::RemoveNode(FilteredList* self, Node* record) {
    const int count = static_cast<int>(self->totalCount);
    int index = 0;
    if (count > 0) {
        Node* const* const records = self->index;
        while (records[index] != record) {
            ++index;
            if (index >= count) break;
            __asm__("" : "+r"(index));
        }
    }
    return RemoveAt(self, index);
}


// 0x0083E5E0 -- four settings keyed by a four-character code, each into its
// own word. The first is bounded and is stored with fourteen bytes of header
// added; a value over the bound is refused outright, and an unknown code is
// ignored.
void SetLimit_83e5e0(void* self, unsigned key, int value) {
    if (key == 0x6d776964u) {
        if (value >= 0 && value <= 0x200) {
            static_cast<SessionTransportConfigPrefix*>(self)->field_c8 = value + 0xe;
        }
        return;
    }
    if (key == 0x6d696e70u) {
        static_cast<SessionTransportConfigPrefix*>(self)->field_d0 = value;
        return;
    }
    if (key == 0x6d6f7574u) {
        static_cast<SessionTransportConfigPrefix*>(self)->field_cc = value;
        return;
    }
    if (key == 0x61647666u) {
        At<int>(self, 0xd4) = value;
    }
}

// 0x0083EC80 -- hand the question on to the registry this object carries at
// +0xA4, or answer nought when it has none. The original does it as a tail
// jump after overwriting its own first argument slot, so the two arguments it
// never looks at are the second and third of what it jumps into.
int Forward_83ec80(void* self, const char* first, const char* second) {
    auto* const registry = At<BroadcastRegistry*>(self, 0xa4);
    if (registry == nullptr) {
        return 0;
    }
    return BroadcastRegistry::ClearEntry(registry, first, second);
}

// 0x0083F660 -- how many bytes are pending, and where they start. A null
// destination asks the count alone; an empty queue writes null rather than the
// buffer it would have written. The count is the answer either way.
int Pending_83f660(void* self, void** buffer) {
    const int pending = At<int>(self, 0x198);
    if (buffer == nullptr) {
        return pending;
    }
    *buffer = pending > 0 ? At<void*>(self, 0x194) : nullptr;
    return pending;
}

// 0x0083F840 -- order two socket addresses. The family word decides both the
// answer when they differ and how much of the rest is worth looking at: six
// bytes for family two, fourteen otherwise. The difference of the two families
// is taken unsigned-widened, so it is never the sign of a sixteen-bit wrap.
// Left out of this file, and why.
//
// 0x0083CE70 -- forwarders.cpp already reaches it through OriginalAt; hooking
//   it would send that call back into our own code instead of the game's.
// 0x0083DF40, 0x0083E150, 0x0083E190 -- the same, from net/docparser.cpp and
//   relay.cpp.
// 0x0083D150, 0x0083D1B0, 0x0083D820, 0x0083D8F0, 0x0083D940, 0x0083D990,
//   0x0083D9C0 -- all seven end in a call to 0x0083D010, which reads esi and
//   edi without writing them: MSVC handed it two arguments in registers no
//   attribute here can name. 0x0083D150 and 0x0083D1B0 do not even set esi
//   themselves, so it is live in through them as well.
// 0x0083D360 -- reads esi without writing it, for the same reason, and
//   0x0083D2B0 that it calls does too.
// 0x0083CED0 (eax, esi), 0x0083DB90 (ecx, esi),
//   0x0083DC70 (eax, edx, ebx), 0x0083E020 (ebx), 0x0083F1D0 (esi) -- each
//   reads a register it never writes, and none of the sets is one this
//   compiler can be told to pass.
// 0x0083DE40 -- cdecl itself, but its whole body is a call to 0x0083DB90,
//   which wants its two arguments in ecx and esi.
// 0x0083F690 -- two block moves that shift a queue down over itself, done four
//   bytes at a time and then one, which is not the same as a byte-wise move
//   when the shift is under four; and it drives 0x0083EF10, which takes its
//   argument in eax. Both are answerable, but not without guessing, and a
//   wrong guess here loses the pending queue.

}  // namespace nfs::net

NFS_BIND_CODE(0x0083ce90, nfs::platform::SleepMilliseconds);
NFS_DIAGNOSTIC_CODE(0x0083ce90, nfs::platform::SleepMilliseconds);
NFS_BIND_CODE(0x0083cea0, nfs::net::ClearState_83cea0);
NFS_DIAGNOSTIC_CODE(0x0083cea0, nfs::net::ClearState_83cea0);
NFS_BIND_CODE(0x0083cf00, nfs::net::MessageKind_83cf00);
NFS_DIAGNOSTIC_CODE(0x0083cf00, nfs::net::MessageKind_83cf00);
NFS_BIND_CODE(0x0083e360, nfs::net::FilteredList::RemoveNode);
NFS_DIAGNOSTIC_CODE(0x0083e360, nfs::net::FilteredList::RemoveNode);
NFS_BIND_CODE(0x0083e5e0, nfs::net::SetLimit_83e5e0);
NFS_DIAGNOSTIC_CODE(0x0083e5e0, nfs::net::SetLimit_83e5e0);
NFS_BIND_CODE(0x0083ec80, nfs::net::Forward_83ec80);
NFS_DIAGNOSTIC_CODE(0x0083ec80, nfs::net::Forward_83ec80);
NFS_BIND_CODE(0x0083f660, nfs::net::Pending_83f660);
NFS_DIAGNOSTIC_CODE(0x0083f660, nfs::net::Pending_83f660);
