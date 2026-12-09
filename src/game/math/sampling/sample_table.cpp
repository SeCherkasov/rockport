#if defined(__x86_64__)
#define NFS_CURVE_REAL Real
#else
#define NFS_CURVE_REAL ::nfs::math::Calculation
#endif
#include "game/math/calculation.h"
#include "game/math/sampling/sample_table.h"
#if defined(__i386__)
#include "game/math/scalar/integer_conversion_x87.h"
#endif
#include "game/math/scalar/integer_conversion.h"
#if !defined(__x86_64__)
#include "core/hook.h"
#endif

namespace nfs::math {
#if defined(__x86_64__)
Calculation NFS_THISCALL SampleTable::Sample(float key) const {
    return WithPrecision([&]<class Real>() -> Calculation {
    const Real position = (static_cast<Real>(key) - start) * step;
    volatile float roundedPosition = static_cast<float>(position);
    const int index = IntegerConversion::ToInt32(position);
    if (index < 0 || roundedPosition < 0.0f) return values[0];
    if (index >= count - 1) return values[count - 1];
    Calculation whole = index;
    if (whole > roundedPosition) whole = static_cast<Real>(whole - 1.0f);
    const Real part = static_cast<Real>(static_cast<Calculation>(roundedPosition) - whole);
    return (Real(1.0f) - part) * values[index] + part * values[index + 1];
    });
}
#else
__attribute__((naked)) ::nfs::math::Calculation NFS_THISCALL SampleTable::Sample(float /*key*/) const {
    // The input and its rounded position share the caller's argument word.
    // Preserve the original _ftol low-EAX index, caller CW, FP load/order,
    // two-slot peak, and wide interpolation return as one ABI boundary.
    __asm__ __volatile__(
        "push %ecx\n\t"
        "flds 8(%esp)\n\t"
        "push %esi\n\t"
        "movl %ecx, %esi\n\t"
        "fsubs 4(%esi)\n\t"
        "push %edi\n\t"
        "movl (%esi), %edi\n\t"
        "fmuls 0xc(%esi)\n\t"
        "fsts 0x10(%esp)\n\t"
        "call " NFS_ASM_TRUNCATE_X87 "\n\t"  // 0x007C4B80
        "movl %eax, %ecx\n\t"
        "testl %ecx, %ecx\n\t"
        "movl %ecx, 8(%esp)\n\t"
        "jl 3f\n\t"
        "flds 0x10(%esp)\n\t"
        "fcomps " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"  // 0x00890968
        "fnstsw %ax\n\t"
        "testb $5, %ah\n\t"
        "jnp 3f\n\t"
        "leal -1(%edi), %eax\n\t"
        "cmpl %eax, %ecx\n\t"
        "jl 1f\n\t"
        "movl 0x10(%esi), %ecx\n\t"
        "flds -4(%ecx,%edi,4)\n\t"
        "pop %edi\n\t"
        "pop %esi\n\t"
        "pop %ecx\n\t"
        "ret $4\n\t"
        "1:\n\t"
        "fildl 8(%esp)\n\t"
        "fcoms 0x10(%esp)\n\t"
        "fnstsw %ax\n\t"
        "testb $0x41, %ah\n\t"
        "jne 2f\n\t"
        "fsubs " NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "\n\t"  // 0x0089096C
        "2:\n\t"
        "fsubrs 0x10(%esp)\n\t"
        "movl 0x10(%esi), %edx\n\t"
        "flds " NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "\n\t"
        "leal (%edx,%ecx,4), %eax\n\t"
        "fsub %st(1), %st\n\t"
        "pop %edi\n\t"
        "pop %esi\n\t"
        "fmuls (%eax)\n\t"
        "fxch %st(1)\n\t"
        "fmuls 4(%eax)\n\t"
        "faddp %st, %st(1)\n\t"
        "pop %ecx\n\t"
        "ret $4\n\t"
        "3:\n\t"
        "movl 0x10(%esi), %eax\n\t"
        "flds (%eax)\n\t"
        "pop %edi\n\t"
        "pop %esi\n\t"
        "pop %ecx\n\t"
        "ret $4");
    __builtin_unreachable();
}
#endif
}  // namespace nfs::math
