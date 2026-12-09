#include "core/hook.h"
#include "core/original.h"
#include "game/math/scalar/transcendentals.h"
#include "game/math/scalar/integer_conversion_x87.h"

// zFEng.obj: more float wrappers from the run 0x005C5710..0x005C57D9 that
// holds the rounding wrappers of frontend/crtround.cpp (0x005C5720,
// 0x005C5750). Nothing in the image refers to any of them. Each answers
// wide in st(0) (or, for the last, in edx:eax), and several hand their
// operand to a CRT intrinsic on the register stack, which no C++ signature
// can say -- so those entries are naked. Where a callee address is needed it goes
// through eax, which the intrinsics write themselves.

namespace nfs::frontend {

// 0x005C5710, 9 bytes. Arc tangent: `fpatan` of the argument over an exact
// 1.0 (`fld1`). Cdecl, `ret`.
__attribute__((naked)) long double ArcTangent_5c5710(float /*value*/) {
    __asm__ __volatile__(
        "flds 4(%esp)\n\t"
        "fld1\n\t"
        "fpatan\n\t"
        "ret");
}

// 0x005C5740: the hyperbolic result returns at full x87 width.
long double Cosh_5c5740(float value) {
    return math::HyperbolicCosine(value);
}

// 0x005C5780, 11 bytes. Natural logarithm: `fyl2x` with ln 2 (`fldln2`) in
// st(1) and the argument in st(0) after the `fxch`. Cdecl, `ret`.
__attribute__((naked)) long double Log_5c5780(float /*value*/) {
    __asm__ __volatile__(
        "flds 4(%esp)\n\t"
        "fldln2\n\t"
        "fxch %st(1)\n\t"
        "fyl2x\n\t"
        "ret");
}

// 0x005C5790, 11 bytes. Common logarithm: the same with lg 2 (`fldlg2`).
// Cdecl, `ret`.
__attribute__((naked)) long double Log10_5c5790(float /*value*/) {
    __asm__ __volatile__(
        "flds 4(%esp)\n\t"
        "fldlg2\n\t"
        "fxch %st(1)\n\t"
        "fyl2x\n\t"
        "ret");
}

// 0x005C57A0: the hyperbolic result returns at full x87 width.
long double Sinh_5c57a0(float value) {
    return math::HyperbolicSine(value);
}

// 0x005C57B0, 9 bytes. Tangent: `fptan` pushes 1.0 over the answer and
// `fstp st(0)` drops it. Cdecl, `ret`.
__attribute__((naked)) long double Tan_5c57b0(float /*value*/) {
    __asm__ __volatile__(
        "flds 4(%esp)\n\t"
        "fptan\n\t"
        "fstp %st(0)\n\t"
        "ret");
}

// 0x005C57C0: the hyperbolic result returns at full x87 width.
long double Tanh_5c57c0(float value) {
    return math::HyperbolicTangent(value);
}

// 0x005C57D0, 9 bytes. The argument loaded and handed to _ftol 0x007C4B80
// by a tail jump; the answer is _ftol's, a 64-bit integer in edx:eax.
// Cdecl, `ret` (the target's).
__attribute__((naked)) long long Truncate_5c57d0(float /*value*/) {
    __asm__ __volatile__(
        "flds 4(%esp)\n\t"
        "movl $" NFS_ASM_TRUNCATE_X87 ", %eax\n\t"  // 0x007C4B80
        "jmp *%eax");
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005c5710, nfs::frontend::ArcTangent_5c5710);
NFS_DIAGNOSTIC_CODE(0x005c5710, nfs::frontend::ArcTangent_5c5710);
NFS_BIND_CODE(0x005c5740, nfs::frontend::Cosh_5c5740);
NFS_DIAGNOSTIC_CODE(0x005c5740, nfs::frontend::Cosh_5c5740);
NFS_BIND_CODE(0x005c5780, nfs::frontend::Log_5c5780);
NFS_DIAGNOSTIC_CODE(0x005c5780, nfs::frontend::Log_5c5780);
NFS_BIND_CODE(0x005c5790, nfs::frontend::Log10_5c5790);
NFS_DIAGNOSTIC_CODE(0x005c5790, nfs::frontend::Log10_5c5790);
NFS_BIND_CODE(0x005c57a0, nfs::frontend::Sinh_5c57a0);
NFS_DIAGNOSTIC_CODE(0x005c57a0, nfs::frontend::Sinh_5c57a0);
NFS_BIND_CODE(0x005c57b0, nfs::frontend::Tan_5c57b0);
NFS_DIAGNOSTIC_CODE(0x005c57b0, nfs::frontend::Tan_5c57b0);
NFS_BIND_CODE(0x005c57c0, nfs::frontend::Tanh_5c57c0);
NFS_DIAGNOSTIC_CODE(0x005c57c0, nfs::frontend::Tanh_5c57c0);
NFS_BIND_CODE(0x005c57d0, nfs::frontend::Truncate_5c57d0);
NFS_DIAGNOSTIC_CODE(0x005c57d0, nfs::frontend::Truncate_5c57d0);
