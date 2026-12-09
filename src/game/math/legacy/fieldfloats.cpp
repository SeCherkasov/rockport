#include "game/math/scalar/integer_conversion.h"
#if defined(__i386__)
#include "core/hook.h"
#include "core/original.h"
#define NFS_MEMBER NFS_THISCALL
#else
#define NFS_MEMBER
#endif

// Float member arithmetic with no reference left in the image: a product
// and a sum of two members, a member stepped up or down by an argument, a
// member truncated through the CRT. Placed with the math by content, as
// math/deadarith.cpp.
//
// Bodies that end on x87 arithmetic and a bare `ret` answer the 80-bit
// st(0): `Calculation`, never narrowed. A `fst`/`fstp DWORD` into the
// member is a float rounding and goes through a `volatile float` slot;
// after `fst` the register keeps the unrounded value, and that is the
// answer.

namespace nfs::math {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x004AC2A0, 6 bytes. Float +0x0C times float +0x00, still wide (the
// +0x04, +0x08 and +0x18 ones are in math/deadarith.cpp). Thiscall, bare
// `ret`.
Calculation NFS_MEMBER Product03_4ac2a0(void* self) {
    return ::nfs::math::WithPrecision([&]<class Real>() -> Calculation {

        return static_cast<Real>(At<float>(self, 0xc)) * At<float>(self, 0x0);
    });
}

// 0x0068DCE0, 13 bytes. Float +0xE4 plus float +0xE0, still wide.
// Thiscall, bare `ret`.
Calculation NFS_MEMBER Sum_68dce0(void* self) {
    return ::nfs::math::WithPrecision([&]<class Real>() -> Calculation {

        return static_cast<Real>(At<float>(self, 0xe4)) + At<float>(self, 0xe0);
    });
}

// 0x0068D260, 13 bytes. Adds the argument to the float at +0x68 (`fld
// arg; fadd [+0x68]; fstp [+0x68]`). Thiscall, `ret 0x4`.
void NFS_MEMBER AddTo_68d260(void* self, float amount) {
    return ::nfs::math::WithPrecision([&]<class Real>() -> void {

        volatile float* const slot = &At<float>(self, 0x68);
        *slot = static_cast<float>(static_cast<Real>(amount) + *slot);
    });
}

// 0x0068DF30, 13 bytes. Takes the argument off the float at +0x04, stores
// the rounded difference (`fst`) and answers it unrounded. Thiscall,
// `ret 0x4`.
Calculation NFS_MEMBER SubtractFrom_68df30(void* self, float amount) {
    return ::nfs::math::WithPrecision([&]<class Real>() -> Calculation {

        volatile float* const slot = &At<float>(self, 0x4);
        const Real difference = static_cast<Real>(*slot) - amount;
        *slot = static_cast<float>(difference);
        return difference;
    });
}

// 0x0068DF50, 13 bytes. Adds the argument to the float at +0x0C (`fld
// arg; fadd [+0xc]`), stores the rounded sum (`fst`) and answers it
// unrounded. Thiscall, `ret 0x4`.
Calculation NFS_MEMBER AddTo_68df50(void* self, float amount) {
    return ::nfs::math::WithPrecision([&]<class Real>() -> Calculation {

        volatile float* const slot = &At<float>(self, 0xc);
        const Real sum = static_cast<Real>(amount) + *slot;
        *slot = static_cast<float>(sum);
        return sum;
    });
}

// 0x004D28A0, 8 bytes. The float at +0x74 through the CRT's _ftol
// (0x007C4B80, reached by a tail jump), whose edx:eax is the answer.
// Thiscall, bare `ret` (the one _ftol ends on).
long long NFS_MEMBER Truncate_4d28a0(void* self) {
    return ::nfs::math::IntegerConversion::ToInt64(At<float>(self, 0x74));
}

}  // namespace nfs::math

#if defined(__i386__)
NFS_BIND_CODE(0x004ac2a0, nfs::math::Product03_4ac2a0);
NFS_DIAGNOSTIC_CODE(0x004ac2a0, nfs::math::Product03_4ac2a0);
NFS_BIND_CODE(0x0068dce0, nfs::math::Sum_68dce0);
NFS_DIAGNOSTIC_CODE(0x0068dce0, nfs::math::Sum_68dce0);
NFS_BIND_CODE(0x0068d260, nfs::math::AddTo_68d260);
NFS_DIAGNOSTIC_CODE(0x0068d260, nfs::math::AddTo_68d260);
NFS_BIND_CODE(0x0068df30, nfs::math::SubtractFrom_68df30);
NFS_DIAGNOSTIC_CODE(0x0068df30, nfs::math::SubtractFrom_68df30);
NFS_BIND_CODE(0x0068df50, nfs::math::AddTo_68df50);
NFS_DIAGNOSTIC_CODE(0x0068df50, nfs::math::AddTo_68df50);
NFS_BIND_CODE(0x004d28a0, nfs::math::Truncate_4d28a0);
NFS_DIAGNOSTIC_CODE(0x004d28a0, nfs::math::Truncate_4d28a0);

#endif
#undef NFS_MEMBER
