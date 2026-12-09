#include "game/net/transport/session_lock.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
int NFS_REGPARM3 Drain_83ef10(void* self);
}  // namespace nfs::net



// Band F: 0x0083F690.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

constexpr unsigned kBuffer = 0x0194u;   // base of the run of records
constexpr unsigned kHeld = 0x0198u;     // bytes of it that are filled
constexpr unsigned kPumping = 0x01d4u;  // re-entry guard around the pump
constexpr unsigned kLock = 0x01a0u;     // the critical section of the object

// 0x0084BD60 and 0x0084BDF0 -- enter and leave the section. Both ours, so
// both calls are CodeAt.

// 0x0083EF10 -- ours: nfs::net::Drain_83ef10. It takes the object in eax and
// nothing on the stack, and answers how many bytes it moved in.
using DrainFn = int NFS_REGPARM3(void*);

}  // namespace

// ---------------------------------------------------------------------------
// 0x0083F690 -- hand the caller whole records out of the object's inbound run,
// and answer how many bytes went out.
//
// cdecl, three stack words, bare `ret`: the object at [esp+0x8] behind one
// push, the destination at [esp+0x14] behind three, and the room for it at
// [esp+0x18]. The original overwrites its own first argument slot with the
// address of the lock at 0x0083F69E and reads it back from there twice, which
// is why the same [esp+0x10] is a pointer and not the object.
//
// The run at +0x194 holds records back to back, each one opening with its own
// length in bytes; +0x198 says how much of the run is filled. Nothing here
// looks at a header beyond that word.
//
// With the run empty the pump at 0x0083EF10 is turned until it says it moved
// nothing, and the guard at +0x1D4 is raised around each turn -- the loop
// re-reads it at the top (0x0083F6C0), so a pump that raises it itself stops
// the turning. An empty run after that answers zero.
//
// A requested size of exactly one is not a size: it means one record, and the
// size is then read out of the first record's own length word (0x0083F706).
//
// Everything that is there and fits goes out in one piece and the run is
// emptied (0x0083F73B); otherwise the records are counted off one length word
// at a time until the next one would not fit, those bytes go out, and what is
// left slides down to the head of the run. A destination of zero is allowed on
// both paths and only the copy is skipped -- the run is emptied or slid just
// the same.
//
// The answer is the number of bytes handed over, and it is read before the run
// is emptied on the whole-run path.
int TakeQueued_83f690(void* self, void* destination, int room) {
    void* const lock = &At<unsigned char>(self, kLock);
    ::nfs::net::SessionLock::Acquire(lock);

    if (At<int>(self, kHeld) == 0) {
        while (At<int>(self, kPumping) <= 0) {
            At<int>(self, kPumping) = 1;
            const int moved = ::nfs::Named<DrainFn>(&::nfs::net::Drain_83ef10)(self);
            At<int>(self, kPumping) = 0;
            if (moved <= 0) {
                break;
            }
        }
    }

    const int held = At<int>(self, kHeld);
    if (held == 0) {
        ::nfs::net::SessionLock::Release(lock);
        return 0;
    }

    unsigned char* const run = At<unsigned char*>(self, kBuffer);

    int wanted = room;
    if (wanted == 1) {
        wanted = *reinterpret_cast<const int*>(run);
    }

    if (held <= wanted) {
        if (destination != nullptr) {
            ::nfs::CopyBlock(destination, run, static_cast<unsigned>(held));
        }
        const int went = At<int>(self, kHeld);
        At<int>(self, kHeld) = 0;
        ::nfs::net::SessionLock::Release(lock);
        return went;
    }

    int taken = 0;
    int length = *reinterpret_cast<const int*>(run);
    if (length <= wanted) {
        for (;;) {
            taken += length;
            length = *reinterpret_cast<const int*>(run + taken);
            if (length + taken > wanted) {
                break;
            }
        }

        if (taken > 0) {
            if (destination != nullptr) {
                ::nfs::CopyBlock(destination, run,
                                 static_cast<unsigned>(taken));
            }
            const int rest = At<int>(self, kHeld) - taken;
            unsigned char* const head = At<unsigned char*>(self, kBuffer);
            ::nfs::CopyBlock(head, head + taken, static_cast<unsigned>(rest));
            At<int>(self, kHeld) -= taken;
        }
    } else {
        taken = 0;
    }

    ::nfs::net::SessionLock::Release(lock);
    return taken;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0083f690, nfs::net::TakeQueued_83f690);
NFS_DIAGNOSTIC_CODE(0x0083f690, nfs::net::TakeQueued_83f690);
