#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/screens/owned_dialog_session.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {

}  // namespace nfs::frontend
namespace nfs::str {
int Compare(const char* left, const char* right);
}  // namespace nfs::str



// ReportRegistrationError, zFe.obj.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

}  // namespace


// 0x005207E0. The reply handler of the online account-registration screen:
// one server refusal in, one localised message box out.
//
// Never called directly. The screen at 0x00534AB0 hands this address to the
// delegate builder 0x007939A0 together with the object it binds, so the two
// arguments arrive from opposite sides -- `reply` from whoever fires the
// delegate, `session` from the bind. Nothing reads eax at any call site
// because there is no call site, hence void.
//
// `reply` carries the refusal as a four-character code at +0x0C, stored as a
// dword and compared as one; read as bytes they spell dupl, dber, mail, pmal,
// ipas, pass, inam, elen, filt, tooy, izip and imst. Zero means the request did
// not fail at all and the screen just posts its own cue.
//
// `session` is the screen: +0x10 is the name of the .fng it drives, +0x124 a
// byte the screen polls to know it must move on, and +0x134 the message box
// this handler put up last time. That box is dismissed first, whatever the
// reply turns out to be.
//
// Almost every code ends the same way: a string is looked up by hash through
// 0x0056BC10 -- which falls back to the hash 0x9BB9CCC3 when the table has no
// such key, so the lookup cannot fail -- and posted through 0x00598970 with
// six fixed decorations. 0x00598970 is variadic: it takes seven fixed
// arguments and passes the address of the eighth on as a va_list, so the codes
// whose text carries a %d supply the numbers after it.
//
// Two details of the original's stack are reproduced literally rather than
// tidied. First, MSVC pre-pushes the numbers a message needs before it looks
// the message up, which is why the length limits appear in the disassembly
// above the lookup they belong to. Second, on the paths where the message
// takes no numbers the pushed hash is never popped and ends up as a spurious
// eighth argument; the format has no specifier to consume it, so it is never
// read, and it is passed here for the same reason it is there.
//
// The odd one out is pmal, which posts nothing: it compares the screen name
// against the first entry of the table at 0x008F3278 ("UI_OLAgeVerif.fng") and
// either returns, or sets the byte at +0x124 and returns.
namespace {

using DismissFn = void(void*);
using StrCmpFn = int(const char*, const char*);
using PostFn = void(const char*, const void*, unsigned, unsigned, unsigned,
                    unsigned, const char*, ...);
using PostShortFn = void(const char*, const void*, unsigned, unsigned, unsigned,
                         const char*, ...);

// The block at 0x00890978 that every message box is decorated with, and the
// three constants that go with it. They are the same in all six posts here.
const void* const kStyle = reinterpret_cast<const void*>(NFS_AT(sharedZeroSentinel));
constexpr unsigned kOne = 1u;
constexpr unsigned kKind = 0x417b2601u;
constexpr unsigned kButton = 0x3098bf25u;

}  // namespace

void ReportRegistrationError_5207e0(void* reply, void* session) {
    ::nfs::frontend::OwnedDialogSession::Dismiss(At<void*>(session, 0x134));
    At<void*>(session, 0x134) = nullptr;

    const unsigned code = At<unsigned>(reply, 0xc);
    if (code == 0) {
        ScreenEventQueue::QueueForName(
            reinterpret_cast<const ScreenPackageStack*>(*reinterpret_cast<void**>(NFS_AT(publishedFrontendController))),
            0xb34a760fu, At<const char*>(session, 0x10), -1, 0xff);
        return;
    }

    if (code == 0x706d616cu) {  // "pmal"
        const char* const* const screens =
            reinterpret_cast<const char* const*>(NFS_AT(data_008F3278));
        if (::nfs::Named<StrCmpFn>(&::nfs::str::Compare)(
                At<const char*>(session, 0x10), screens[0]) == 0) {
            return;
        }
        At<unsigned char>(session, 0x124) = 1;
        return;
    }

    if (code == 0x69706173u || code == 0x696e616du) {  // "ipas", "inam"
        // Both texts read "between %d and %d characters"; the limits are four
        // and sixteen and are pushed before the lookup.
        const unsigned key = code == 0x69706173u ? 0xd29a1a18u : 0x4da10f66u;
        const char* const screen = At<const char*>(session, 0x10);
        const char* const text = ::nfs::frontend::language::LookupText(key);
        ::nfs::CodeAt<PostFn>(0x00598970u)(screen, kStyle, kOne, kKind, kButton,
                                           kButton, text, 4, 0x10);
        return;
    }

    if (code == 0x656c656eu) {  // "elen"
        const char* const screen = At<const char*>(session, 0x10);
        const char* const text =
            ::nfs::frontend::language::LookupText(0x6864bfedu);
        ::nfs::CodeAt<PostFn>(0x00598970u)(screen, kStyle, kOne, kKind, kButton,
                                           kButton, text, 0x32);
        return;
    }

    if (code == 0x746f6f79u) {  // "tooy"
        // The only code posted through 0x00598A30, which carries one decoration
        // fewer. The trailing hash is the unpopped push described above.
        const char* const screen = At<const char*>(session, 0x10);
        const char* const text =
            ::nfs::frontend::language::LookupText(0x87983521u);
        ::nfs::CodeAt<PostShortFn>(0x00598a30u)(screen, kStyle, kOne, kKind,
                                                kButton, text, 0x87983521u);
        return;
    }

    if (code == 0x697a6970u || code == 0x696d7374u) {  // "izip", "imst"
        // These two carry their text in the image rather than in the string
        // table, and are the only posts with no trailing argument at all.
        const char* const text =
            code == 0x697a6970u
                ? reinterpret_cast<const char*>(NFS_AT(rdata_0089C5CC))
                : reinterpret_cast<const char*>(NFS_AT(rdata_0089C598));
        ::nfs::CodeAt<PostFn>(0x00598970u)(At<const char*>(session, 0x10),
                                           kStyle, kOne, kKind, kButton,
                                           kButton, text);
        return;
    }

    unsigned key = 0x2eb94b88u;  // anything the server did not name
    switch (code) {
        case 0x6475706cu: key = 0x67f1d911u; break;  // "dupl"
        case 0x64626572u: key = 0x91c92a94u; break;  // "dber"
        case 0x6d61696cu: key = 0x7e77208cu; break;  // "mail"
        case 0x70617373u: key = 0xc042c11cu; break;  // "pass"
        case 0x66696c74u: key = 0xfe641264u; break;  // "filt"
        default: break;
    }
    const char* const screen = At<const char*>(session, 0x10);
    const char* const text = ::nfs::frontend::language::LookupText(key);
    ::nfs::CodeAt<PostFn>(0x00598970u)(screen, kStyle, kOne, kKind, kButton,
                                       kButton, text, key);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005207E0, nfs::frontend::ReportRegistrationError_5207e0);
NFS_DIAGNOSTIC_CODE(0x005207E0, nfs::frontend::ReportRegistrationError_5207e0);
