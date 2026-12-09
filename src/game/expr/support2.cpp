#include "game/math/scalar/power.h"
#include "game/math/scalar/inverse_trigonometry.h"
#include "game/math/scalar/transcendentals.h"
#include "game/math/scalar/remainder.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/curves/curve_basis_tables.h"

// More of the expression evaluator's math built-ins (the others are in
// expr/support.cpp; the table that names them is in expr/mathbuiltins.cpp,
// seeded by 0x005D7B70). The remaining naked entries call x87 intrinsics
// with register-stack operands. The typed entries keep the same rounding.
//
// The built-ins answer the float's bits in eax: the wide result is rounded
// by `fstp DWORD PTR [esp+0x4]` into the argument slot and read back.

namespace nfs::expr {

namespace {
unsigned RoundedWord(long double answer) {
    unsigned result;
    asm volatile("fstps %0" : "=m"(result) : "t"(answer) : "st");
    return result;
}
} // namespace

// 0x005CCDA0, 18 bytes. "asin": arc sine through 0x007C44E0. Cdecl, `ret`.
unsigned Asin_5ccda0(float value) {
    return RoundedWord(math::ArcSine(value));
}

// 0x005CCDC0, 18 bytes. "acos": arc cosine through 0x007C4410. Cdecl,
// `ret`.
unsigned Acos_5ccdc0(float value) {
    return RoundedWord(math::ArcCosine(value));
}

// 0x005CCE20: "sinh" returns the rounded float bits in EAX.
unsigned Sinh_5cce20(float value) {
    return RoundedWord(math::HyperbolicSine(value));
}

// 0x005CCE40: "cosh" returns the rounded float bits in EAX.
unsigned Cosh_5cce40(float value) {
    return RoundedWord(math::HyperbolicCosine(value));
}

// 0x005CCE60: "tanh" returns the rounded float bits in EAX.
unsigned Tanh_5cce60(float value) {
    return RoundedWord(math::HyperbolicTangent(value));
}

// 0x005CCEF0, 22 bytes. "mod": the remainder through 0x007C9B0A (fprem
// loop); the first argument is loaded first and so sits in st(1) as the
// dividend. Cdecl, `ret`.
unsigned Mod_5ccef0(float value, float divisor) {
    return RoundedWord(math::TruncatedRemainder(value, divisor));
}

// 0x005CCF10: the expression result is the rounded float word in EAX.
unsigned Pow_5ccf10(float base, float exponent) {
    return RoundedWord(math::PowerOfFloats(base, exponent));
}

// 0x005C5770, 14 bytes. The same remainder as Mod_5ccef0, but nothing in
// the image refers to it and it answers wide in st(0): no rounding, no
// eax. Cdecl, `ret`.
long double Remainder_5c5770(float value, float divisor) {
    return math::TruncatedRemainder(value, divisor);
}

// The table pickers: each answers one of two 0x40-byte tables in .rdata,
// the second when the argument is 1 (`dec eax` sets the flags before the
// `mov eax,<first>` that does not touch them). Nothing in the image refers
// to them; the tables sit beside the evaluator's constants at 0x008A316C.

// 0x005CB980, 18 bytes. 0x008A31C0 for 1, 0x008A3180 otherwise. Cdecl,
// `ret`.
unsigned Table_5cb980(int which) {
    return which == 1
        ? math::CurveBasisAddress(math::CurveBasis::Interpolating)
        : math::CurveBasisAddress(math::CurveBasis::Bezier);
}

// 0x005CB9A0, 18 bytes. 0x008A32C0 for 1, 0x008A3280 otherwise. Cdecl,
// `ret`.
unsigned Table_5cb9a0(int which) {
    return which == 1
        ? math::CurveBasisAddress(math::CurveBasis::InterpolatingSecondDerivative)
        : math::CurveBasisAddress(math::CurveBasis::BezierSecondDerivative);
}

// 0x005CB9C0, 18 bytes. 0x008A3240 for 1, 0x008A3200 otherwise. Cdecl,
// `ret`.
unsigned Table_5cb9c0(int which) {
    return which == 1
        ? math::CurveBasisAddress(math::CurveBasis::InterpolatingDerivative)
        : math::CurveBasisAddress(math::CurveBasis::BezierDerivative);
}

// 0x005CD1E0, 5 bytes. One reference taken: the count at +0x0 goes up;
// answers this. The partner of ReleaseRef_5cd1f0 (expr/support.cpp),
// which sits right after it; nothing in the image refers to this one.
// Thiscall, `ret`.
void* NFS_THISCALL AddRef_5cd1e0(void* self) {
    ++*static_cast<unsigned*>(self);
    return self;
}

// 0x005CDD50, 19 bytes. CopyRetain_5cd250 (expr/support.cpp) in place:
// when `target` is not null, the handle at `source` is copied into it and
// the count of what it names raised. Reached from 0x005D16B0. Cdecl, `ret`.
void ConstructCopy_5cdd50(void* target, void* source) {
    if (target == nullptr) {
        return;
    }
    unsigned* const held = *static_cast<unsigned**>(source);
    ++*held;
    *static_cast<unsigned**>(target) = held;
}

}  // namespace nfs::expr

NFS_BIND_CODE(0x005ccda0, nfs::expr::Asin_5ccda0);
NFS_DIAGNOSTIC_CODE(0x005ccda0, nfs::expr::Asin_5ccda0);
NFS_BIND_CODE(0x005ccdc0, nfs::expr::Acos_5ccdc0);
NFS_DIAGNOSTIC_CODE(0x005ccdc0, nfs::expr::Acos_5ccdc0);
NFS_BIND_CODE(0x005cce20, nfs::expr::Sinh_5cce20);
NFS_DIAGNOSTIC_CODE(0x005cce20, nfs::expr::Sinh_5cce20);
NFS_BIND_CODE(0x005cce40, nfs::expr::Cosh_5cce40);
NFS_DIAGNOSTIC_CODE(0x005cce40, nfs::expr::Cosh_5cce40);
NFS_BIND_CODE(0x005cce60, nfs::expr::Tanh_5cce60);
NFS_DIAGNOSTIC_CODE(0x005cce60, nfs::expr::Tanh_5cce60);
NFS_BIND_CODE(0x005ccef0, nfs::expr::Mod_5ccef0);
NFS_DIAGNOSTIC_CODE(0x005ccef0, nfs::expr::Mod_5ccef0);
NFS_BIND_CODE(0x005ccf10, nfs::expr::Pow_5ccf10);
NFS_DIAGNOSTIC_CODE(0x005ccf10, nfs::expr::Pow_5ccf10);
NFS_BIND_CODE(0x005c5770, nfs::expr::Remainder_5c5770);
NFS_DIAGNOSTIC_CODE(0x005c5770, nfs::expr::Remainder_5c5770);
NFS_BIND_CODE(0x005cb980, nfs::expr::Table_5cb980);
NFS_DIAGNOSTIC_CODE(0x005cb980, nfs::expr::Table_5cb980);
NFS_BIND_CODE(0x005cb9a0, nfs::expr::Table_5cb9a0);
NFS_DIAGNOSTIC_CODE(0x005cb9a0, nfs::expr::Table_5cb9a0);
NFS_BIND_CODE(0x005cb9c0, nfs::expr::Table_5cb9c0);
NFS_DIAGNOSTIC_CODE(0x005cb9c0, nfs::expr::Table_5cb9c0);
NFS_BIND_CODE(0x005cd1e0, nfs::expr::AddRef_5cd1e0);
NFS_DIAGNOSTIC_CODE(0x005cd1e0, nfs::expr::AddRef_5cd1e0);
NFS_BIND_CODE(0x005cdd50, nfs::expr::ConstructCopy_5cdd50);
NFS_DIAGNOSTIC_CODE(0x005cdd50, nfs::expr::ConstructCopy_5cdd50);
