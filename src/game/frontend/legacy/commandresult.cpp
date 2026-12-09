#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/screens/owned_dialog_session.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {

}  // namespace nfs::frontend



// 0x005343B0, 291 bytes, cdecl, bare `ret` -- two stack words, the second read
// first (`mov esi,[esp+0xc]` at 0x005343B1, one push in) and the first after
// two more pushes (`mov edi,[esp+0x10]` at 0x005343C2). ecx is never read, so
// this is not a thiscall. One caller, 0x00549BA0.
//
// The second word owns a handle at its +0x124: 0x0056C6E0 is given it and the
// field is cleared (0x005343C6). That happens whatever the rest decides.
//
// The first word's +0xC is a four-character tag, and it splits the body in
// two. Zero means no tag, and then the second word's +0x10 is looked up
// through 0x00516AF0 and 0x005B8550 with key 0x43578DEA and whatever comes
// back is handed to 0x00514CC0.
//
// Non-zero and the tag chooses a key for a message. First the name at
// 0x00890978 is copied into the hub's +0x134 through 0x0056E3C0, then:
//
//   0x6475706C -> 0x5498E449      0x66696C74 -> 0x346CA432
//   0x69706572 -> 0xE16C24E3      0x6D617870 -> 0x39B57034
//   0x696E616D -> 0x4904CDDE with two extra words, 3 and 0xC
//
// and anything else takes 0x39B57034 as well: the test for 0x696E616D at
// 0x00534451 jumps BACK to the `push 0x39b57034` at 0x0053442B when it fails,
// so 0x6D617870 and the default are one and the same arm.
//
// 0x00598970 is variadic -- seven fixed words and a va_list from the eighth
// (`lea eax,[esp+0x20]` at 0x00598978) -- and the key word doubles as the
// eighth: it was pushed for 0x0056BC10, only four bytes come off at 0x00534466
// on the 0x696E616D arm and none at all on the others, so what 0x0056BC10 was
// given is still standing when 0x00598970 is called. The two arms differ only
// in that, 0x20 against 0x24 of cleanup: eight words on the common arm, nine
// on 0x696E616D.
//
// The first word's +0xC is read twice, before and after the 0x0056E3C0 call
// (0x005343D0 and 0x005343F4), and the message's own first word is the second
// argument's +0x10 read at 0x005343FC into edi -- which overwrites the first
// argument, so nothing reads it again.
//
// Both halves then fall into the same tail at 0x005344B5: 0x00516BE0 with key
// 0xAF0BBD92 over the second word's +0x10.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

void* Field(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x0056C6E0: cdecl, bare `ret`, one stack word. Ours since 15 September
// as nfs::frontend::DismissOwnedScreen_56c6e0, hence CodeAt.
using ReleaseFn = void(void* handle);

// 0x0056E3C0: thiscall, `ret 0x4`. Ours as nfs::frontend::CopyName<0xc0, 0x84>.
using CopyNameFn = void NFS_THISCALL(void* target, const void* name);

// 0x0056BC10: cdecl, bare `ret`, one stack word. Ours as
// nfs::frontend::FindOrFallback.

// 0x00598970: cdecl, bare `ret`, seven fixed words and then a va_list.
// Not ours yet.
using AnnounceFn = void(void* first, const void* second, int third,
                        unsigned fourth, int fifth, int sixth, void* seventh,
                        ...);

// 0x00516AF0 and 0x005B8550: thiscall, `ret 0x4`. Ours as
// nfs::frontend::LookupName and nfs::frontend::FindByMatcher.


}  // namespace

void AnnounceCommandResult_5343b0(void* command, void* owner) {
    ::nfs::frontend::OwnedDialogSession::Dismiss(At<void*>(owner, 0x124));
    At<unsigned>(owner, 0x124) = 0u;

    if (At<unsigned>(command, 0xc) != 0u) {
        ::nfs::CodeAt<CopyNameFn>(0x0056e3c0u)(
            Field(NFS_OBJ(bss_0091CF90, .field_00), 0x134),
            reinterpret_cast<const void*>(NFS_AT(sharedZeroSentinel)));

        const unsigned tag = At<unsigned>(command, 0xc);
        void* const target = At<void*>(owner, 0x10);

        if (tag == 0x696e616du) {
            void* const found = reinterpret_cast<void*>(::nfs::frontend::FindOrFallback(0x4904cddeu));
            ::nfs::CodeAt<AnnounceFn>(0x00598970u)(
                target, reinterpret_cast<const void*>(NFS_AT(sharedZeroSentinel)), 1,
                0x417b2601u, -1, -1, found, 3, 0xc);
        } else {
            unsigned key = 0x39b57034u;
            if (tag == 0x6475706cu) {
                key = 0x5498e449u;
            } else if (tag == 0x66696c74u) {
                key = 0x346ca432u;
            } else if (tag == 0x69706572u) {
                key = 0xe16c24e3u;
            }
            void* const found = reinterpret_cast<void*>(::nfs::frontend::FindOrFallback(key));
            ::nfs::CodeAt<AnnounceFn>(0x00598970u)(
                target, reinterpret_cast<const void*>(NFS_AT(sharedZeroSentinel)), 1,
                0x417b2601u, -1, -1, found, key);
        }
    } else {
        void* const named = At<void*>(owner, 0x10);
        if (named != nullptr) {
            void* const node = ScreenPackageStack::FindCurrentPackage(static_cast<const char*>(named));
            if (node != nullptr) {
                void* const found =
                    static_cast<FEPackage*>(node)->FindObjectByHash(0x43578deau);
                if (found != nullptr) {
                    FEObject::ShowTree(reinterpret_cast<FEObject*>(found));
                }
            }
        }
    }

    ScreenEventQueue::QueueForName(
        reinterpret_cast<const ScreenPackageStack*>(NFS_OBJ(publishedFrontendController)),
        reinterpret_cast<void*>(0xaf0bbd92u), static_cast<const char*>(At<void*>(owner, 0x10)), -1, 0xff);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005343b0, nfs::frontend::AnnounceCommandResult_5343b0);
NFS_DIAGNOSTIC_CODE(0x005343b0, nfs::frontend::AnnounceCommandResult_5343b0);
