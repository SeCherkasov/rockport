#include "game/net/sessions/session_request_queue.h"
#include "game/memory/runtime_memory.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/rooms/lobbycore.h"

namespace nfs::net {
int ReleaseSlot_840590(void* self, int handle);;
using ReleaseSlot_840590Fn = int(void* self, int handle);;
}  // namespace nfs::net

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
}  // namespace nfs::net
namespace nfs::sweep49 {
void Release_8443d0(void* table);
}  // namespace nfs::sweep49



// Band F: 0x00793460 -- empty the registry singleton and close the session it
// was standing on. The object is the one 0x00794F80 answers: six rings of two
// words each laid out end to end from `this` (the same six 0x0078FFB0 inserts
// into, see `net/sessiontable.cpp`), then the session at +0x38 and the shared
// table at +0x3C.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x00652B00 -- a five-byte relay to 0x007C7250, replaced by us. The call site
// is cdecl with one stack word (`push edx; call; add esp,0x4` at 0x00793486).
using FreeFn = void* (void* block);

// 0x00840590 -- cdecl, two stack words. Ours: nfs::net::ReleaseSlot_840590.
using ReleaseSlotFn = int (void* session, int slot);

// 0x008443D0 -- cdecl, one stack word. Ours: nfs::sweep49::Release_8443d0.
using ReleaseTableFn = void(void* table);

constexpr unsigned kRings = 6u;
constexpr unsigned kRingBytes = 8u;


}  // namespace

// ---------------------------------------------------------------------------
// 0x00793460 -- thiscall, no stack word, bare `ret` at 0x0079350B. The object
// comes in ecx and is held in edi. None of the three callers (0x00794815,
// 0x00794A9C, 0x0079F568) looks at eax afterwards -- the second overwrites it
// with -1 on the next instruction -- so this is void.
//
// The six rings are emptied first. Each turn re-reads the head word rather
// than trusting the node in hand, because the unlink below writes into that
// very word: the node's own previous link is the head itself for the first
// node of the ring. The `cmp edx,ebx` at 0x00793476 stands above the four
// unlink stores and its flags are read by the `je` at 0x00793484 -- `mov` does
// not touch flags -- so the test is on the node, not on anything the unlink
// produced, and a null node is unlinked but not freed.
//
// The session at +0x38 is closed only when there is one, and the order inside
// that branch is the original's: the outstanding requests are reset, the six
// slots are given back one at a time, the link is dropped with reason zero,
// the shared table is released if there is one, and the session itself is
// closed last. Every one of those still reads +0x38 out of the object rather
// than from a register, which is why +0x38 is only cleared at the end.
//
// The eight fields below the branch are cleared whether or not there was a
// session: 0x007934F2 is the target of the `je` at 0x0079349E.
void NFS_THISCALL LobbyCore_Reset(void* self) {
    auto* const core = static_cast<::nfs::net::LobbyCore*>(self);
    for (unsigned ring = 0; ring < kRings; ++ring) {
        void* const head = static_cast<unsigned char*>(self) + ring * kRingBytes;
        void* node = At<void*>(head, 0);
        while (node != head) {
            void* const first = At<void*>(head, 0);
            void* const next = At<void*>(first, 0);
            void* const previous = At<void*>(first, 4);
            At<void*>(previous, 0) = next;
            At<void*>(next, 4) = previous;

            if (node != nullptr) {
                ::nfs::memory::runtime::Release(node);
            }
            node = At<void*>(head, 0);
        }
    }

    if (core->field_38 != nullptr) {
        ::nfs::net::LobbyCore::ClearRequests(static_cast<::nfs::net::LobbyCore*>(self));

        for (int slot = 0; slot < 6; ++slot) {
            ::nfs::Named<::nfs::net::ReleaseSlot_840590Fn>(&::nfs::net::ReleaseSlot_840590)(
                core->field_38, slot);
        }

        SessionRequestQueue::ResetReason(
            static_cast<SessionRequestQueue*>(core->field_38), 0);

        if (core->field_3c != nullptr) {
            ::nfs::Named<ReleaseTableFn>(&::nfs::sweep49::Release_8443d0)(core->field_3c);
            core->field_3c = nullptr;
        }

        SessionRequestQueue::Close(static_cast<SessionRequestQueue*>(core->field_38));
        core->field_38 = nullptr;
    }

    core->field_40 = nullptr;
    core->loginCancel = nullptr;
    core->loginCancelContext = nullptr;
    core->field_4c = 0u;
    core->field_4d = 0u;
    core->field_70 = 0u;
    core->field_71 = 0u;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00793460, nfs::net::LobbyCore_Reset);
NFS_DIAGNOSTIC_CODE(0x00793460, nfs::net::LobbyCore_Reset);
