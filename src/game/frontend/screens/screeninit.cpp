#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/main_menu_transition.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/language/package_text.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/save/memcard_prompt_text.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::str {
unsigned HashUpperUnsigned(const char* text);
}  // namespace nfs::str



// 0x00543F90, 640 bytes, thiscall, bare `ret` -- `this` in ecx and nothing on
// the stack. No caller reaches it by address: it is a vtable slot, which is why
// the database found it by the padding in front of it rather than by a call.
//
// It is the settle of one screen, and it runs the same three-step select six
// times over: the owner of the screen name at `this`+0x10 is looked up
// (0x00516AF0, called outright), the widget carrying a key is found
// (0x005B8550), and the answer -- a null when any step refuses -- is handed to
// a subtree walk. The first four walks clear (0x00514CC0) and the last two mark
// (0x00514C70), and that asymmetry is the original's.
//
// Between them, three widgets are flagged through 0x0051A1E0 and 0x0051A230,
// which raise and drop bit 26 on everything matching a tag, and two texts are
// published under 0xF9363F30 and 0xFB8B67D1.
//
// The seventh select is the four-step one: the widget named "HANDLER" has its
// entry named "FORWARD" made current and that entry's +0x10 cleared. Both names
// are hashed here rather than written as constants because the original hashes
// them here -- the two `call 0x005AF1C0` at 0x0054415B and 0x00544167 -- and
// the order matters only in that "FORWARD" is hashed first and used second.
//
// The tail runs once and never again: the byte at `this`+0x74 is compared with
// one and set to one, two messages go to the registry, and the byte is copied
// into +0x26 of the object behind 0x0091CB20. The second message is the hash of
// "INITIALIZE_SCREEN".
//
// The MSVC idiom that has to be read carefully here is the deferred cleanup:
// four of the `push eax` that feed 0x00514CC0 and 0x00514C70 are never cleaned
// by a `call`-local `add esp`, and their words are swept up by the next
// `add esp,0x1C` or `add esp,0x14` together with two or three later calls'.
// Counting them as one call's arguments would make 0x005252D0 look like it
// takes four.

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

// 0x0056BC10: the text behind a hash, or a fallback. cdecl, one word. Replaced
// by nfs::frontend::FindOrFallback, hence CodeAt.

// 0x0051A230 and 0x0051A1E0: drop and raise bit 26 on everything matching a
// tag. cdecl, two words, bare `ret`. Replaced by nfs::frontend::Clear_51a230
// and nfs::frontend::Set_51a1e0, hence CodeAt.
// The first word is the screen name -- the same `this`+0x10 every other
// call here takes.
using FlagFn = void(const char* screen, unsigned tag);

// 0x00516AF0: the owner of a screen name. thiscall, `ret 0x4`. Replaced by
// nfs::frontend::LookupName, hence CodeAt.

// 0x005B8550: the entry of that owner carrying one key. thiscall, `ret 0x4`.
// Replaced by nfs::frontend::FindByMatcher, hence CodeAt.

// 0x005B1360: the entry of a widget carrying one key. thiscall, `ret 0x4`.
// Replaced by nfs::frontend::FindEntryByKey, hence CodeAt.
using EntryFn = void* NFS_THISCALL(void* widget, unsigned key);

// 0x005B8400: make that entry the current one. thiscall, `ret 0x8`. Replaced
// by nfs::frontend::MakeEntryCurrent, hence CodeAt.
using CurrentFn = void NFS_THISCALL(void* widget, void* entry, char force);

// 0x005252D0: publish one formatted value on a named screen. cdecl, variadic.
using StoreFn = int(const char* screen, unsigned key, const char* format, ...);

// 0x00515E90: cdecl, two words, bare `ret`.
using SettleFn = void(const char* screen, unsigned key);

// 0x005AF1C0: bStringHash of an upper-cased name. cdecl, one word. Replaced by
// nfs::str::HashUpperUnsigned, hence CodeAt.
using HashFn = unsigned(const char* text);


void* Select(const char* screen, unsigned key) {
    if (screen == nullptr) {
        return nullptr;
    }
    void* const owner = ScreenPackageStack::FindCurrentPackage(screen);
    if (owner == nullptr) {
        return nullptr;
    }
    return static_cast<FEPackage*>(owner)->FindObjectByHash(key);
}

unsigned Hash(unsigned text) {
    return ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(
        reinterpret_cast<const char*>(text));
}

}  // namespace

void NFS_THISCALL SettleHandlerScreen_543f90(void* self) {
    Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().flags)) |= 0xa000000u;

    ::nfs::frontend::MemcardPromptText::SetText(
        self, ::nfs::frontend::language::LookupText(0xa0b434a2u));

    ::nfs::CodeAt<FlagFn>(0x0051a230u)(At<const char*>(self, 0x10),
                                      0xb8a7c6ccu);
    FEObject::ShowTree(reinterpret_cast<FEObject*>(Select(At<const char*>(self, 0x10), 0xb8a7c6ccu)));
    FEObject::ShowTree(reinterpret_cast<FEObject*>(Select(At<const char*>(self, 0x10), 0xf9363f30u)));
    ::nfs::frontend::FormatPackageText(
        At<const char*>(self, 0x10), 0xf9363f30u,
        ::nfs::frontend::language::LookupText(0x417b25e4u));

    ::nfs::CodeAt<FlagFn>(0x0051a230u)(At<const char*>(self, 0x10),
                                      0xb8a7c6cdu);
    FEObject::ShowTree(reinterpret_cast<FEObject*>(Select(At<const char*>(self, 0x10), 0xb8a7c6cdu)));
    FEObject::ShowTree(reinterpret_cast<FEObject*>(Select(At<const char*>(self, 0x10), 0xfb8b67d1u)));
    ::nfs::frontend::FormatPackageText(
        At<const char*>(self, 0x10), 0xfb8b67d1u,
        ::nfs::frontend::language::LookupText(0x2b07a03du));

    ::nfs::CodeAt<FlagFn>(0x0051a1e0u)(At<const char*>(self, 0x10),
                                      0xb8a7c6ceu);
    FEObject::HideTree(reinterpret_cast<FEObject*>(Select(At<const char*>(self, 0x10), 0xb8a7c6ceu)));
    FEObject::HideTree(reinterpret_cast<FEObject*>(Select(At<const char*>(self, 0x10), 0xfde09072u)));

    ::nfs::CodeAt<SettleFn>(0x00515e90u)(At<const char*>(self, 0x10),
                                             0xb8a7c6ccu);

    {
        const char* const screen = At<const char*>(self, 0x10);
        const unsigned forward = Hash(NFS_AT(rdata_0089E46C));  // "FORWARD"
        const unsigned handler = Hash(NFS_AT(rdata_0089E464));  // "HANDLER"
        void* const widget = Select(screen, handler);
        if (widget != nullptr) {
            void* const entry =
                static_cast<::nfs::frontend::FEObject*>(widget)->FindScript(reinterpret_cast<const void*>(forward));
            if (entry != nullptr) {
                static_cast<::nfs::frontend::FEObject*>(widget)->MakeScriptCurrent(entry, 0);
                At<unsigned>(entry, 0x10) = 0u;
            }
        }
    }

    if (At<unsigned char>(self, 0x74) == 1u) {
        return;
    }
    At<unsigned char>(self, 0x74) = 1u;

    ScreenEventQueue::QueueForName(
        reinterpret_cast<const ScreenPackageStack*>(NFS_OBJ(publishedFrontendController)), 0xc0f2ae7cu,
        At<const char*>(self, 0x10), -4, 0xff);

    void* const registry = NFS_OBJ(publishedFrontendController);
    const char* const screen = At<const char*>(self, 0x10);
    ScreenEventQueue::QueueForName(
        reinterpret_cast<const ScreenPackageStack*>(registry), Hash(NFS_AT(rdata_0089B854)),  // "INITIALIZE_SCREEN"
        screen, -4, 0xff);

    At<unsigned char>(NFS_OBJ(bss_0091CB20, .field_00), 0x26) =
        At<unsigned char>(self, 0x74);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00543f90, nfs::frontend::SettleHandlerScreen_543f90);
NFS_DIAGNOSTIC_CODE(0x00543f90, nfs::frontend::SettleHandlerScreen_543f90);
