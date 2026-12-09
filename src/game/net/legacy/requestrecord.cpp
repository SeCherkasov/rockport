#include "game/net/platform/network_clock.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/net/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
}  // namespace nfs::net



// 0x00846D50 -- file a request in one of the object's twenty-byte slots and
// answer the ticket it was given.
//
// The slots run from +0x910, twenty bytes apart, indexed by the same small
// integer the caller passes everywhere else in this band. The record is
//
//   +0x00  the kind, copied out of the global table at 0x0090D360
//   +0x04  the ticket, taken from the running counter at +0x1C
//   +0x08  the deadline in ticks, or zero when the request never expires
//   +0x0C  the second stack word
//   +0x10  the first stack word
//
// It stands alone here because no other body of this batch touches that
// object.

namespace nfs::net {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The work, behind the thunk below.
int FileRequestBody(int seconds, void* self, int slot,
                    void* first, void* second) {
    // A run of zero or fewer seconds is not an error and not a clamp: it is
    // "no deadline", and the tick counter is not read at all. The guard is
    // `test ebx,ebx; jle` at 0x00846D55 over the zero already in eax.
    unsigned deadline = 0u;
    if (seconds > 0) {
        deadline = ::nfs::net::ReadEndpointClock(
                       At<unsigned>(self, 0x0c)) +
                   static_cast<unsigned>(seconds) * 1000u;
    }

    unsigned char* const record = static_cast<unsigned char*>(self) + 0x910 +
                                  static_cast<unsigned>(slot) * 20u;

    At<unsigned>(record, 0x00) =
        Global<unsigned>(NFS_AT(data_0090D360) + static_cast<unsigned>(slot) * 4u);

    // The ticket is the counter after it is stepped, not before, and the
    // original reads it back out of the record rather than keeping it in a
    // register (`mov eax,DWORD PTR [ecx+0x914]` at 0x00846DA7). The value is
    // the same either way; reading it back is what it wrote.
    At<int>(self, 0x1c) += 1;
    At<int>(record, 0x04) = At<int>(self, 0x1c);

    At<unsigned>(record, 0x08) = deadline;
    At<void*>(record, 0x0c) = second;
    At<void*>(record, 0x10) = first;

    return At<int>(record, 0x04);
}

}  // namespace

// ---------------------------------------------------------------------------
// The boundary. Three registers come in and two stack words follow them. eax
// carries the run in seconds (`mov ebx,eax` is the second instruction and
// nothing wrote eax first), esi the object (`mov eax,DWORD PTR [esi+0xc]`),
// edi the slot (`mov edx,DWORD PTR [edi*4+0x90d360]`); the two words are read
// at [esp+0x8] and [esp+0xc] behind one push, which is the first and the
// second. The `ret` is bare, so the caller takes those two back.
//
// The eax-esi-edi shape has a family of its own in src/core/preserve.h. The
// four-register form was reached for first, with the edx slot spent on an
// argument nobody fills; that compiled to the same thing, but its marker told
// `make livein` this replacement receives edx from its caller, which it does
// not -- edx is written before it is read at 0x00846D6D.
NFS_TAKE_EAX_ESI_EDI_CDECL_R(2, int, FileRequest_846d50,
                             (int, void*, int, void*, void*),
                             FileRequestBody)

}  // namespace nfs::net

NFS_BIND_CODE(0x00846d50, nfs::net::FileRequest_846d50);
NFS_DIAGNOSTIC_CODE(0x00846d50, nfs::net::FileRequest_846d50);
