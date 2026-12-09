#include "game/frontend/packages/fepackage.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/garage/customization_mode.h"
#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void SetField24_515b90(void* object, unsigned value);
}  // namespace nfs::frontend



// 0x007A61F0 -- fill a run of numbered fields on a page with one of three sets
// of values, chosen by two flags, and hide the fields the chosen set does not
// reach.
//
// thiscall, `ret` with no operand, no stack arguments. Nothing consistent is
// left in eax and its one caller, 0x007B0C30, does not look, so `void`.
//
// -- reading the argument lists --------------------------------------------
//
// Every pair of calls here leaves one argument on the stack for the next call,
// and the running `add esp` is the only thing that says how many arguments
// each one really takes. Getting it wrong slides the frame by four bytes with
// nothing to warn:
//
//   push value; push key; push page; call 0x005251A0; add esp,0x8
//   push eax;                        call 0x00515B90; add esp,0x8
//
// 0x005251A0 is `ret`, cdecl, two arguments -- (page, key) -- and the value
// pushed underneath is not one of them. The `add esp,0x8` uncovers it again so
// that 0x00515B90 (`ret`, cdecl, two arguments) gets (field, value). The same
// shape without a value is the hide:
//
//   push key; push page; call 0x00524850;  push eax; call 0x00514C70
//
// with 0x00524850 `ret`, cdecl, two arguments and 0x00514C70 `ret`, cdecl,
// one. Those leave everything on the stack and are swept at the end of the
// branch -- 0x20 for the second branch, 0x2C for the third, and both numbers
// come out exactly right only if the arities above are the ones listed.
//
// -- the three sets --------------------------------------------------------
//
// 0x00575B20 and 0x00575B40 are `ret`, cdecl, no arguments, and each answers a
// byte read straight out of a global (0x0091D3D1 and 0x0091D3D2). They are
// asked in that order and the first one that answers non-zero wins.
//
//   first flag set:   seven values into 0xEB957471..77, nothing hidden
//   second flag set:  five values into 0xEB957471..75, then 0x47DF0E22 and
//                     0x47DF0E23 hidden
//   neither:          four values into 0xEB957471..74, then 0x47DF0E21,
//                     0x47DF0E22 and 0x47DF0E23 hidden
//
// The runs shorten and the hidden list lengthens together, which is what makes
// the three sets one decision rather than three. The values themselves are
// hashes and are left as numbers.
//
// The page is re-read from +0x10 before every single call, as the original
// re-reads it; the calls are opaque and could in principle move it.

namespace nfs::frontend {
namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x005251A0 then 0x00515B90 -- find the numbered field and give it a value.
inline void SetField(void* self, unsigned key, unsigned value) {
    void* const field = FEPackage::FindCurrentObjectByHash(
        static_cast<const char*>(At<void*>(self, 0x10)), key, FEObjectKind::Image);
    ::nfs::Named<void(void*, unsigned)>(&::nfs::frontend::SetField24_515b90)(field, value);
}

// 0x00524850 then 0x00514C70 -- find the numbered field and hide it.
inline void HideField(void* self, unsigned key) {
    void* const field = FEPackage::FindCurrentObjectByHash(
        static_cast<const char*>(At<void*>(self, 0x10)), key);
    FEObject::HideTree(reinterpret_cast<FEObject*>(field));
}

}  // namespace

void NFS_THISCALL ApplyVariantFields_7a61f0(void* self) {
    if (::nfs::frontend::customization_mode::IsPerformance() != 0) {
        SetField(self, 0xeb957471u, 0x4887f351u);
        SetField(self, 0xeb957472u, 0x4f424e0fu);
        SetField(self, 0xeb957473u, 0x6fea04c8u);
        SetField(self, 0xeb957474u, 0x8e284227u);
        SetField(self, 0xeb957475u, 0x00190eb6u);
        SetField(self, 0xeb957476u, 0x7373f1efu);
        SetField(self, 0xeb957477u, 0xd142d3e3u);
        return;
    }

    if (::nfs::frontend::customization_mode::IsParts() != 0) {
        SetField(self, 0xeb957471u, 0xaf393dbau);
        SetField(self, 0xeb957472u, 0xf375276eu);
        SetField(self, 0xeb957473u, 0xc51a4f62u);
        SetField(self, 0xeb957474u, 0xc19491ccu);
        SetField(self, 0xeb957475u, 0x25a4375eu);
        HideField(self, 0x47df0e22u);
        HideField(self, 0x47df0e23u);
        return;
    }

    SetField(self, 0xeb957471u, 0xd35f04c0u);
    SetField(self, 0xeb957472u, 0xa9135927u);
    SetField(self, 0xeb957473u, 0x0db89e17u);
    SetField(self, 0xeb957474u, 0x8ba602fcu);
    HideField(self, 0x47df0e21u);
    HideField(self, 0x47df0e22u);
    HideField(self, 0x47df0e23u);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007a61f0, nfs::frontend::ApplyVariantFields_7a61f0);
NFS_DIAGNOSTIC_CODE(0x007a61f0, nfs::frontend::ApplyVariantFields_7a61f0);
