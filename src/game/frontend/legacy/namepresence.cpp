#include "core/original_data/shared/text_tokens.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/language/package_text.h"
#include "game/containers/intrusive_list_disposal.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/original_data/objects.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/legacy/statspanel.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void SetTagged_515bb0(void* record, unsigned tag);
}  // namespace nfs::frontend
namespace nfs::str {
int Compare(const char* left, const char* right);
}  // namespace nfs::str



// 0x0057D570 -- bring a screen into line with whether the name at +0x10 is
// actually set, then hand the message on to the children.
//
// thiscall with one stack argument (`ret 0x4`).  The argument is compared
// UNSIGNED against 1 by the very first instruction (`cmp DWORD PTR [esp+0x4],
// 0x1; jbe`), so zero and one both take the short path.
//
// 0x00890978 is not a name: those four bytes are zero, which is where MSVC
// pooled the empty string.  The test is therefore `the name exists and is not
// empty`, written as `bStrCmp(name, "") != 0`, and the address is kept rather
// than a literal `""` of our own so that `make consts` sees the same word the
// original mentions.
//
// Both halves do the same thing to the same attribute -- 0x00524A10 asks
// whether a pair is already set, 0x00524920 sets it -- and differ only in the
// second number: 0x5079C8F8 when the name is there, 0x0016A259 when it is not.
// The question is asked first and the setting skipped when the answer is yes,
// which is what the `jne` at 0x0057D5B8 and 0x0057D641 say.
//
// The two widget writes pass the key twice over: 0x005251A0 is given 0x5BC as
// the key and 0x00515BB0 is given 0x5BC as the value, and the same for 0x682.
// The original shares the outer `push` between the two calls (0x0057D5D5 is
// 0x00515BB0's second argument, 0x0057D5DA is 0x005251A0's key), which is why
// `add esp,0x8` appears where a reader expects 0xC.
//
// The tail is the ordinary intrusive circular list: the link lives at +0x4 and
// the container is four bytes below it, so an empty list has `self->+0x4 ==
// self + 4` and the walk stops before its first turn.  The `xor esi,esi` path
// at 0x0057D66A exists because the compiler wrote the container arithmetic as
// a guarded subtraction; it cannot be reached with a well-formed list, and the
// guard is written out rather than folded away so the walk keeps the original's
// shape.  The call is through a real vtable (`mov edx,[esi]; mov ecx,esi;
// call DWORD PTR [edx+0xc]`), slot three, thiscall.

namespace nfs::frontend {
namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x00460D20 -- bStrCmp, cdecl, two stack arguments, bare `ret`.
using CompareFn = int(const char* left, const char* right);

// 0x00524A10 -- cdecl, three stack arguments, bare `ret`; the answer is in al.
using HasPairFn = unsigned char(const char* screen, unsigned key,
                                unsigned value);

// 0x00524920 -- cdecl, four stack arguments, bare `ret`.

// 0x005251A0 -- cdecl, two stack arguments, bare `ret`.  All four of these
// take the screen by NAME: each of them opens the same way, `mov ecx,ds:
// 0x91CADC; push <it>; call 0x00516AF0`, and 0x00516AF0 walks the argument
// byte by byte looking for a terminator.

// 0x00515BB0 -- cdecl, two stack arguments, bare `ret`.  It guards its own
// null (0x00515BB5).
using SetFieldFn = void(void* widget, unsigned value);

// 0x005252D0 -- cdecl and variadic, bare `ret`: the trailing text is a
// format, and everything after it is its arguments.
using SetTextFn = int (const char* screen, unsigned key, const char* format,
                       ...);

// The slot at +0xC of the vtable, i.e. index three.
using NotifyFn = void NFS_THISCALL(void* node);

const char* const kEmptyName = reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel));
const char* const kTextFormat = reinterpret_cast<const char*>(NFS_AT(singleStringFormat));

constexpr unsigned kPairKey = 0x8a41f5b9u;
constexpr unsigned kNamedValue = 0x5079c8f8u;
constexpr unsigned kUnnamedValue = 0x0016a259u;
constexpr unsigned kNameField = 0xeb43ccb0u;

// The container four bytes below a link, with the guard the original writes
// around the subtraction.
inline void* Container(void* link) {
    if (link == nullptr) {
        return nullptr;
    }
    return static_cast<unsigned char*>(link) - 4;
}

}  // namespace

void StatsPanel::Destroy() {
    dispatchTable = NFS_AT(rdata_008A15B4, 8);
    reinterpret_cast<containers::IntrusiveObjectList*>(&field_4)->Clear();
}

void NFS_THISCALL StatsPanel::DestroyElement(void* storage) {
    static_cast<StatsPanel*>(storage)->Destroy();
}

StatsPanel* NFS_THISCALL StatsPanel::DeleteStorage(StatsPanel* self, unsigned flags) {
    self->Destroy();
    if ((flags & 1u) != 0) memory::runtime::Release(self);
    return self;
}

void NFS_THISCALL StatsPanel_Draw(void* self, unsigned state) {
    auto* const statsPanel = static_cast<::nfs::frontend::StatsPanel*>(self);
    const char* const name = statsPanel->field_10;

    bool named = false;
    if (state > 1u && name != nullptr) {
        named = ::nfs::Named<CompareFn>(&::nfs::str::Compare)(name, kEmptyName) != 0;
    }

    if (named) {
        const char* const screen = statsPanel->field_14;
        if (::nfs::CodeAt<HasPairFn>(0x00524a10u)(screen, kPairKey,
                                                  kNamedValue) == 0) {
            ::nfs::frontend::FEPackage::SelectCurrentObjectScript(statsPanel->field_14, kPairKey, kNamedValue, 1u);
        }

        ::nfs::Named<SetFieldFn>(&::nfs::frontend::SetTagged_515bb0)(
            FEPackage::FindCurrentObjectByHash(statsPanel->field_14, 0x5bcu, FEObjectKind::Image),
            0x5bcu);
        ::nfs::Named<SetFieldFn>(&::nfs::frontend::SetTagged_515bb0)(
            FEPackage::FindCurrentObjectByHash(statsPanel->field_14, 0x682u, FEObjectKind::Image),
            0x682u);

        ::nfs::frontend::FormatPackageText(statsPanel->field_14, kNameField,
                                              kTextFormat,
                                              statsPanel->field_10);
    } else {
        const char* const screen = statsPanel->field_14;
        if (::nfs::CodeAt<HasPairFn>(0x00524a10u)(screen, kPairKey,
                                                  kUnnamedValue) == 0) {
            ::nfs::frontend::FEPackage::SelectCurrentObjectScript(statsPanel->field_14, kPairKey, kUnnamedValue, 1u);
        }
    }

    void* node = Container(statsPanel->field_4);
    void* const sentinel =
        Container(static_cast<unsigned char*>(self) + 4);

    while (node != sentinel) {
        NotifyFn** const table = *reinterpret_cast<NotifyFn***>(node);
        table[3](node);
        node = Container(At<void*>(node, 0x4));
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0057d570, nfs::frontend::StatsPanel_Draw);
NFS_DIAGNOSTIC_CODE(0x0057d570, nfs::frontend::StatsPanel_Draw);

NFS_BIND_CODE(0x0058c610, nfs::frontend::StatsPanel::DestroyElement);
NFS_DIAGNOSTIC_CODE(0x0058c610, nfs::frontend::StatsPanel::DestroyElement);
NFS_BIND_CODE(0x0058c620, nfs::frontend::StatsPanel::DeleteStorage);
NFS_DIAGNOSTIC_CODE(0x0058c620, nfs::frontend::StatsPanel::DeleteStorage);
