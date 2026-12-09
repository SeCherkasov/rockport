#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/owned_dialog_session.h"
#include "game/net/sessions/session_ring_owner.h"
#include "game/frontend/screens/screen_stack.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
unsigned char NFS_THISCALL NameMatches_516b90(void* self, const char* name);

void NFS_THISCALL StoreByte_5b07f0(void* /*self*/, void* target, unsigned char value);
void* SingletonAt9b4c08();
}  // namespace nfs::frontend
namespace nfs::net {
int NFS_THISCALL Availability_78b260(void* self);
void DropCallback_837090(void* stream);
}  // namespace nfs::net



// 0x0053F560, 193 bytes, thiscall, `ret 0x4` -- `this` in ecx (`mov esi,ecx`
// at 0x0053F561) and one stack word read as a byte at 0x0053F5E6. Nine callers,
// all in the same band: 0x0053F630, 0x0053F850, 0x0053F910, 0x0053F9F0,
// 0x0053FA90, 0x0053FF60, 0x00540020, 0x0054C080 and 0x0055F7D0.
//
// Two halves that share nothing but the frame.
//
// The first releases what the object holds at +0x2C, and it runs only when
// something is held and 0x0078B260 on the object at 0x009B42A4 answers zero --
// that is the network availability of nfs::net::Availability_78b260, and a
// non-zero answer leaves the held thing alone.
//
// Releasing it is 0x0056C6E0 either way; what differs is the screen stack.
// 0x00598390 turns the held word into an object, and when that object's name
// (+0x10) is the one the registry at 0x0091CADC is showing -- 0x00516B90 --
// the release stands alone. Otherwise one screen is popped as well. A held word
// 0x00598390 does not resolve takes the same second path, which is why the
// `je` at 0x0053F586 lands on the pop.
//
// Then the slot is cleared and the screen named by this+0x10 is looked up in
// the registry and has its byte raised through 0x005B07F0. The original loads
// ecx for that call at 0x0053F5DB, but 0x005B07F0 is stdcall and reads only the
// stack, so the load carries nothing.
//
// The second half belongs to the byte argument alone: set, and with the state
// of 0x0078C730 reporting 1 at +0xFC and a non-null +0xF8, that +0xF8 goes to
// 0x00837090. The original asks 0x0078C730 again at each of the three steps
// rather than keeping the answer, and so does this.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x0078B260: thiscall, bare `ret`, nothing on the stack. Replaced by
// nfs::net::Availability_78b260, hence CodeAt.
using AvailabilityFn = int NFS_THISCALL(void* self);

// 0x00598390: the object one held word names. cdecl, one word, bare `ret`.
// Not ours.
using ResolveFn = void*(void* held);

// 0x00516B90: does the registry show the screen of that name. thiscall,
// `ret 0x4`. Replaced by nfs::frontend::NameMatches_516b90, hence CodeAt.
using MatchFn = unsigned char NFS_THISCALL(void* registry, const char* name);

// 0x0056C6E0: release that held word. cdecl, one word, bare `ret`. Ours
// since 15 September, frontend/ownedscreen.cpp.
using ReleaseFn = void(void* held);

// 0x005258B0: pop that many screens off the registry's stack. thiscall,
// `ret 0x4`. Replaced by nfs::frontend::PopScreens_5258b0, hence CodeAt.
using PopFn = void NFS_THISCALL(void* registry, int count);

// 0x00516AF0: the screen of that name. thiscall, `ret 0x4`. Replaced by
// nfs::frontend::LookupName, hence CodeAt.

// 0x005B07F0: `mov [target+0x28],value` and nothing else. stdcall, `ret 0x8`,
// ecx untouched. Replaced by nfs::frontend::StoreByte_5b07f0, hence CodeAt.
using StoreFn = void NFS_THISCALL (void* /*self*/, void* target, unsigned char value);

// 0x0078C730: the game state. cdecl, nothing on the stack. Replaced by ours,
// hence CodeAt.
using StateFn = void*();

// 0x00837090: cdecl, one word, bare `ret`. Not ours.
using HandOverFn = void(void* value);

}  // namespace

void NFS_THISCALL CloseDialog_53f560(void* self, unsigned char alsoHandOver) {
    if (At<void*>(self, 0x2c) != nullptr &&
        ::nfs::Named<AvailabilityFn>(&::nfs::net::Availability_78b260)(
            reinterpret_cast<void*>(::nfs::net::SessionRingOwner::GlobalAddress())) == 0) {
        void* const named =
            ::nfs::frontend::OwnedDialogSession::ResolveAs<ResolveFn>(At<void*>(self, 0x2c));

        bool shown = false;
        if (named != nullptr) {
            shown = ::nfs::Named<MatchFn>(&::nfs::frontend::NameMatches_516b90)(
                        NFS_OBJ(publishedFrontendController),
                        At<const char*>(named, 0x10)) != 0;
        }

        if (shown) {
            ::nfs::frontend::OwnedDialogSession::Dismiss(At<void*>(self, 0x2c));
        } else {
            ::nfs::frontend::OwnedDialogSession::Dismiss(At<void*>(self, 0x2c));
            ::nfs::frontend::ScreenPackageStack::PopAs<PopFn>(NFS_OBJ(publishedFrontendController), 1);
        }

        At<void*>(self, 0x2c) = nullptr;

        const char* const name = At<const char*>(self, 0x10);
        void* const registry = NFS_OBJ(publishedFrontendController);
        ::nfs::Named<StoreFn>(&::nfs::frontend::StoreByte_5b07f0)(nullptr, 
            ScreenPackageStack::FindPackage(static_cast<const ScreenPackageStack*>(registry), name), 1);
    }

    if (alsoHandOver == 0) {
        return;
    }
    if (At<int>(::nfs::Named<StateFn>(&::nfs::frontend::SingletonAt9b4c08)(), 0xfc) != 1) {
        return;
    }
    if (At<void*>(::nfs::Named<StateFn>(&::nfs::frontend::SingletonAt9b4c08)(), 0xf8) == nullptr) {
        return;
    }
    ::nfs::Named<HandOverFn>(&::nfs::net::DropCallback_837090)(
        At<void*>(::nfs::Named<StateFn>(&::nfs::frontend::SingletonAt9b4c08)(), 0xf8));
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0053f560, nfs::frontend::CloseDialog_53f560);
NFS_DIAGNOSTIC_CODE(0x0053f560, nfs::frontend::CloseDialog_53f560);
