#include "game/frontend/language/package_text.h"
#include "game/frontend/widgets/feobject.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/screens/career_event_result_screen.h"
#include "game/frontend/career/milestone_icons.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
unsigned NFS_REGPARM3 FindByHash(unsigned unused_eax, unsigned key);
unsigned NFS_THISCALL SetPositionName_56a670(void* self, unsigned char alternate, unsigned key);
void SetField24_515b90(void* object, unsigned value);
void* SelectByName(const char* name, const void* key);
}  // namespace nfs::frontend



// 0x0057D750, 268 bytes, thiscall, `ret 0x10` -- `this` in ecx (`mov esi,ecx`
// at 0x0057D75F) and four stack words. Three callers: 0x0058E520, 0x005A28E0
// and 0x005A29B0.
//
// The third word is a float and the fourth a string: the first is loaded by
// `fld DWORD PTR [esp+0xc]` at 0x0057D750, before any push, and the fourth is
// re-read at 0x0057D785 as [esp+0x24] with two words standing and handed on as
// the only vararg of the first 0x005252D0.
//
// The float is added into self+0x30 and stored back rounded (`fstp` at
// 0x0057D766), and the field is read again at 0x0057D826 for the second
// readout -- which is why the sum goes through a volatile slot here: without
// it GCC is free to keep the wide x87 value and print a number the original
// never stored.
//
// 0x005252D0 is variadic: its three fixed words are the name, the widget's key
// and a format, and everything after that is the format's own arguments
// (`lea edx,[esp+0x2c]` at 0x00525334 into bVSPrintf). It is called three
// times over self+0x10:
//
//   0xE526D0D2 with "%s" and the fourth argument
//   0xE1045A4F with "%s: %$0.0f", a looked-up string and the float argument
//   0x324F7792 with "%s: %$0.0f", a looked-up string and self+0x30
//
// Both looked-up strings come from 0x0056BB80 with a fallback: 0x29B1B96A and
// 0x5CCF949A each fall back to 0x9BB9CCC3 when they answer zero.
//
// The branch in the middle is on the float argument against 0x00890968, which
// holds 0.0f. `fnstsw; test ah,0x41; jne` at 0x0057D7B1 takes C3 and C0
// together, so the jump is taken for equal, less and unordered alike, and only
// a strictly greater value falls through. That is `amount > 0.0f` written
// plainly -- a NaN goes with the jump, and `>` is false on NaN in C++ too.
// Greater clears the widget's subtree through 0x00514CC0, otherwise it is
// marked through 0x00514C70; both take the widget 0x00524850 answers for
// 0xE1045A4F.
//
// The tail selects 0x5079C8F8 in self+0x2C.
namespace nfs::frontend {
namespace {


// The original pushes the address of its own string in .rdata; a literal of
// ours would put a second copy in the module, and a string edited in the image
// would then never reach us.
const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x0056A670: thiscall, `ret 0x8`. Ours as
// nfs::frontend::SetPositionName_56a670.
using PositionFn = unsigned NFS_THISCALL(void* self, unsigned char alternate,
                                         unsigned key);

// 0x00515B90: cdecl, bare `ret`, two stack words. Ours as
// nfs::frontend::SetField24_515b90.
using SetFieldFn = void(void* object, unsigned value);

// 0x005252D0: cdecl, bare `ret`, three fixed words and a format's own
// arguments after them. Not ours yet.
using PublishFn = int (void* named, unsigned key, const char* format, ...);

// 0x00524850: cdecl, bare `ret`, two stack words. Ours as
// nfs::frontend::SelectByName.
using SelectFn = void*(const char* name, const void* key);

// 0x0056BB80: the key arrives in edx and nothing in eax. Ours as
// nfs::frontend::FindByHash.
using FindByHashFn = unsigned NFS_REGPARM3(unsigned unused_eax, unsigned key);

// 0x00514D10: cdecl, bare `ret`, three stack words. Ours as
// nfs::frontend::SelectEntryByKey.

const char* LookupText(unsigned key) {
    unsigned text = ::nfs::Named<FindByHashFn>(&::nfs::frontend::FindByHash)(0, key);
    if (text == 0u) {
        text = ::nfs::Named<FindByHashFn>(&::nfs::frontend::FindByHash)(0, 0x9bb9ccc3u);
    }
    return reinterpret_cast<const char*>(text);
}

}  // namespace

void NFS_THISCALL PublishScoreDelta_57d750(void* self, int alternate,
                                           unsigned key, float amount,
                                           const char* label) {
    auto* const obj = static_cast<::nfs::frontend::CareerEventResultScreen*>(self);
    volatile float slot = At<float>(self, 0x30) + amount;
    At<float>(self, 0x30) = slot;

    ::nfs::Named<PositionFn>(&::nfs::frontend::SetPositionName_56a670)(
        self, static_cast<unsigned char>(alternate), key);
    ::nfs::Named<SetFieldFn>(&::nfs::frontend::SetField24_515b90)(
        obj->field_2c,
        MilestoneIconHash(key, alternate));

    ::nfs::frontend::FormatPackageText(const_cast<char*>(obj->base.packageName),
                                              0xe526d0d2u, "%s", label);

    void* const widget = ::nfs::Named<SelectFn>(&::nfs::frontend::SelectByName)(
        obj->base.packageName,
        reinterpret_cast<const void*>(0xe1045a4fu));
    if (amount > Global<const float>(NFS_AT(sharedFloatZero))) {
        FEObject::ShowTree(reinterpret_cast<FEObject*>(widget));
    } else {
        FEObject::HideTree(reinterpret_cast<FEObject*>(widget));
    }

    ::nfs::frontend::FormatPackageText(const_cast<char*>(obj->base.packageName),
                                              0xe1045a4fu, Text(NFS_AT(rdata_008A0F18)),
                                              LookupText(0x29b1b96au), amount);

    ::nfs::frontend::FormatPackageText(
        const_cast<char*>(obj->base.packageName), 0x324f7792u, Text(NFS_AT(rdata_008A0F18)),  // "%s: %$0.0f"
        LookupText(0x5ccf949au), At<float>(self, 0x30));

    ::nfs::frontend::FEObject::SelectScriptByHash(
        reinterpret_cast<::nfs::frontend::FEObject*>(obj->field_2c), 0x5079c8f8u, 1);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0057d750, nfs::frontend::PublishScoreDelta_57d750);
NFS_DIAGNOSTIC_CODE(0x0057d750, nfs::frontend::PublishScoreDelta_57d750);
