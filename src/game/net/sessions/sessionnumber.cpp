#include "game/net/sessions/channel_record_table.h"
#include "game/net/platform/network_clock.h"
#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
int Query_8519e0(void* record, unsigned tag);
}  // namespace nfs::net



// One body from the 0x00840AA0..0x00840C54 stretch of the online layer: the
// integer half of a property lookup, keyed by a four-letter tag packed into a
// word. Its five callers all sit in the game proper (0x00735B60, 0x007974F0,
// 0x0079CBB0, 0x0079F360, 0x007A0320), and every one of them asks for one
// number about a session.
//
// The keys, read as the four bytes of the immediate the original compares
// against, low byte first: ntxe, host, inat, lcnt, locl, logn, more, rflg,
// room, secu, slot, stat, stim, susp, tick. An unknown key answers -1.
//
// Twelve of the fifteen are one field of the session, and the layout they
// give is written out beside each. Three are not:
//
//   host and secu hand the question on to 0x008519E0 against the object at
//   +0x00 -- host asking it for `addr` rather than for its own key -- and
//   answer 0 when there is no such object. The original does that with a
//   `jmp` after writing over its own two argument slots, which for a cdecl
//   target is a call whose answer is returned unchanged;
//
//   tick hands the object at +0x00 to 0x00852430, which is a five-byte thunk
//   to 0x0084BCB0, which is itself a `jmp` through the import slot at
//   0x008900A4 -- KERNEL32's GetTickCount. That takes no arguments at all, so
//   the pointer the original pushes is never looked at; the original pushes it
//   anyway and takes it back off itself; ReadEndpointClock retains that word.
//
//   lcnt answers from the two counters at +0x20A0 and +0x20A4 when the flag
//   at +0x2098 is set, and otherwise walks a list: 0x00844A10 opens it,
//   0x0083E390 says how long it is, 0x0083E3B0 fetches an entry, and +0x10 of
//   each entry is summed. The length is asked for again at the end of every
//   turn, which is why it is not read once into a bound; a list that answers
//   nothing at all leaves the -1 the original loads before it opens the list.
//
// Every call is written as `CodeAt` on the address the original names. All
// five targets end in a plain `ret` and are cleaned up by the caller.

namespace nfs::net {
namespace {

template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

}  // namespace

// 0x00840AA0.
int SessionNumber_840aa0(const void* session, unsigned key) {
    switch (key) {
        case 0x6578746eu:  // ntxe
            return At<int>(session, 0x1888);

        case 0x686f7374u: {  // host
            void* const inner = At<void*>(session, 0x00);
            if (inner == nullptr) {
                return 0;
            }
            return ::nfs::Named<int(void*, unsigned)>(&::nfs::net::Query_8519e0)(
                inner, 0x61646472u);
        }

        case 0x696e6174u: {  // inat
            const int first = At<int>(session, 0x1888);
            if (first == 0) {
                return 0;
            }
            const int second = At<int>(session, 0x188c);
            if (second == 0) {
                return 0;
            }
            return first != second ? 1 : 0;
        }

        case 0x6c636e74u: {  // lcnt
            if (At<int>(session, 0x2098) != 0) {
                return At<int>(session, 0x20a4) + At<int>(session, 0x20a0);
            }

            void* const list = ::nfs::net::ChannelRecordTable::MemberList(session, 0);
            if (list == nullptr) {
                return -1;
            }

            int total = 0;
            int length = ::nfs::CodeAt<int(void*)>(0x0083e390u)(list);
            if (length > 0) {
                int index = 0;
                do {
                    const void* const entry =
                        ::nfs::CodeAt<const void*(void*, int)>(0x0083e3b0u)(
                            list, index);
                    total += At<int>(entry, 0x10);
                    ++index;
                    length = ::nfs::CodeAt<int(void*)>(0x0083e390u)(list);
                } while (index < length);
            }
            return total;
        }

        case 0x6c6f636cu:  // locl
            return At<int>(session, 0x188c);

        case 0x6c6f676eu:  // logn
            return At<unsigned char>(session, 0x15a8) != 0 ? 1 : 0;

        case 0x6d6f7265u:  // more
            return At<int>(session, 0x1890);

        case 0x72666c67u:  // rflg
            return At<int>(session, 0x17e8);

        case 0x726f6f6du:  // room
            return At<int>(session, 0x17e4);

        case 0x73656375u: {  // secu
            void* const inner = At<void*>(session, 0x00);
            if (inner == nullptr) {
                return 0;
            }
            return ::nfs::Named<int(void*, unsigned)>(&::nfs::net::Query_8519e0)(
                inner, 0x73656375u);
        }

        case 0x736c6f74u:  // slot
            return At<int>(session, 0x189c);

        case 0x73746174u:  // stat
            return At<int>(session, 0x08);

        case 0x7374696du:  // stim
            return At<int>(session, 0x1d3c);

        case 0x73757370u:  // susp
            return At<int>(session, 0x0c);

        case 0x7469636bu:  // tick
            return static_cast<int>(ReadEndpointClock(At<void*>(session, 0x00)));

        default:
            return -1;
    }
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00840aa0, nfs::net::SessionNumber_840aa0);
NFS_DIAGNOSTIC_CODE(0x00840aa0, nfs::net::SessionNumber_840aa0);
