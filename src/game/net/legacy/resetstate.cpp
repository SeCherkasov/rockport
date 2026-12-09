#include "game/net/sessions/pending_request.h"
#include "game/net/stats/reporting_players.h"
#include "game/memory/runtime_memory.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// One body: 0x00790180, one of the numbered handlers -- three stack words, of
// which the first is never read -- that puts the browser's own state back to
// nothing and lets go of the object hanging at +0x40.
//
// The message is the second word and the object the third; the first is the
// number the table hands every slot, and this body has no use for it. That is
// what the frame says: the furthest slot it reads is [esp+0x14] behind two
// pushes, which is the third argument, and it reads the second at [esp+0x8]
// before it pushes anything at all.
//
// The byte at +0x4D is the answer to "did this end cleanly": set first and
// taken down again when the message carries a reason at +0xC.
//
// Clears the four player names and the separate report string.
//
// The object at +0x40 goes in three steps and the middle one re-reads the word
// rather than reusing the register: its callback at +0x18 is told first, with
// the message and the callback's own word at +0x1C; then the object is torn
// down through 0x0078FBC0 and given back through 0x00652B00; then the word is
// cleared. A missing callback skips only the notification.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// The word at +0x18 of the object: a flat pointer in the object and not a
// vtable slot, so the message goes on the stack and nothing goes in ecx.
using TellFn = void(void* message, unsigned param);

// 0x00652B00, ours: cdecl, the block its one argument.
using FreeFn = void* (void* block);

constexpr unsigned kClean = 0x4d;
constexpr unsigned kHeld = 0x40;

}  // namespace

// 0x00790180. cdecl, three stack arguments, plain `ret`.
void ResetState_790180(int /*unused_number*/, void* message, void* self) {
    At<volatile unsigned char>(self, kClean) = 1;
    if (At<const volatile int>(message, 0xc) != 0) {
        At<volatile unsigned char>(self, kClean) = 0;
    }

    ClearReportingState();

    void* const held = At<void*>(self, kHeld);
    if (held == nullptr) {
        return;
    }

    TellFn* const tell = At<TellFn*>(held, 0x18);
    if (tell != nullptr) {
        tell(message, At<unsigned>(held, 0x1c));
    }

    void* const again = At<void*>(self, kHeld);
    if (again != nullptr) {
        ::nfs::net::PendingRequest::ReleasePayload(again);
        ::nfs::memory::runtime::Release(again);
    }
    At<void*>(self, kHeld) = nullptr;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00790180, nfs::net::ResetState_790180);
NFS_DIAGNOSTIC_CODE(0x00790180, nfs::net::ResetState_790180);
