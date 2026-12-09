#include "game/frontend/packages/fepackage.h"
#include "game/frontend/language/package_text.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/widgets/feobject.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void Set_51a1e0(void* key, unsigned tag);
}  // namespace nfs::frontend



// 0x00535760, 253 bytes, thiscall, bare `ret` -- `this` in ecx (`mov ebx,ecx`
// at 0x00535763) and no stack words. One caller, 0x00554750.
//
// Everything is reached through self+0x10, which is re-read before each of the
// four things the body does rather than kept.
//
// First 0x005252D0 is given four words: self+0x10, 0x1AB2B613, what 0x0056BC10
// answers for 0x984B3ECB, and 0x984B3ECB itself. The last is not pushed twice
// -- it is the word pushed for 0x0056BC10 at 0x00535768, still standing when
// the outer call is made, and `add esp,0x10` at 0x00535781 takes all four off
// at once. 0x005252D0 is variadic (`lea edx,[esp+0x2c]` at 0x00525334 hands
// the rest of the frame to bVSPrintf), so that leftover word is its first
// vararg and the third word is the format the lookup answered.
//
// Then two identical blocks, one for 0x005B8550's key 0xB8A7C6CC and one for
// 0xF9363F30. Each looks the name up through 0x00516AF0 over the registry at
// 0x0091CADC, finds the widget, asks it for the entry keyed 0x00163C76, makes
// that entry current with a zero second word through 0x005B8400 and then
// clears the entry's +0x10. Any null along the way ends that block.
//
// The third block finds the widget for key 0x07F9DCA9 and hands it -- or a
// null, which is what the `xor eax,eax` at 0x00535840 is for -- to
// 0x00514C70. That word is not cleaned either: `add esp,0xc` at 0x00535856
// takes it off together with the two 0x0051A1E0 gets, and 0x0051A1E0 reads
// only [esp+4] and [esp+8], so it is two arguments and a leftover, not three.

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

// 0x0056BC10: cdecl, bare `ret`, one stack word. Ours as
// nfs::frontend::FindOrFallback.

// 0x005252D0: cdecl, bare `ret`, variadic -- three fixed words and then
// whatever the format wants: it looks the widget up, formats the third word
// through bVSPrintf at 0x005253F, and publishes the result. Not ours yet.
using ApplyFn = int (void* named, unsigned matcher, const char* format, ...);

// 0x00516AF0 and 0x005B8550: thiscall, `ret 0x4`. Ours as
// nfs::frontend::LookupName and nfs::frontend::FindByMatcher.

// 0x005B1360: thiscall, `ret 0x4`. Ours as nfs::frontend::FindEntryByKey.

// 0x005B8400: thiscall, `ret 0x8`. Ours as nfs::frontend::MakeEntryCurrent.

// 0x0051A1E0: cdecl, bare `ret`, two stack words. Ours as
// nfs::frontend::Set_51a1e0.
using SetFn = void(void* named, unsigned key);

void* Widget(void* named, unsigned key) {
    if (named == nullptr) {
        return nullptr;
    }
    void* const node = ScreenPackageStack::FindCurrentPackage(static_cast<const char*>(named));
    if (node == nullptr) {
        return nullptr;
    }
    return static_cast<FEPackage*>(node)->FindObjectByHash(key);
}

void ClearCurrentEntry(void* named, unsigned key) {
    void* const widget = Widget(named, key);
    if (widget == nullptr) {
        return;
    }
    void* const entry = static_cast<FEObject*>(widget)->FindScript(
        reinterpret_cast<const void*>(0x00163c76u));
    if (entry == nullptr) {
        return;
    }
    static_cast<FEObject*>(widget)->MakeScriptCurrent(entry, 0);
    At<unsigned>(entry, 0x10) = 0u;
}

}  // namespace

void NFS_THISCALL ClearChoiceWidgets_535760(void* self) {
    void* const found = reinterpret_cast<void*>(::nfs::frontend::FindOrFallback(0x984b3ecbu));
    ::nfs::frontend::FormatPackageText(At<void*>(self, 0x10), 0x1ab2b613u,
                                            static_cast<const char*>(found),
                                            0x984b3ecbu);

    ClearCurrentEntry(At<void*>(self, 0x10), 0xb8a7c6ccu);
    ClearCurrentEntry(At<void*>(self, 0x10), 0xf9363f30u);

    FEObject::HideTree(reinterpret_cast<FEObject*>(Widget(At<void*>(self, 0x10), 0x07f9dca9u)));
    ::nfs::Named<SetFn>(&::nfs::frontend::Set_51a1e0)(At<void*>(self, 0x10), 0xb8a7c6ccu);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00535760, nfs::frontend::ClearChoiceWidgets_535760);
NFS_DIAGNOSTIC_CODE(0x00535760, nfs::frontend::ClearChoiceWidgets_535760);
