#include "game/math/scalar/sine.h"

#if defined(__i386__)
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/math/original_data/objects.h"

namespace nfs::math {
// The sine, over a sixteen-bit angle and without a call into the library. The
// argument is brought into the half-turn either side of zero, the sign is
// carried out separately, and what is left goes through nine terms of the
// series. The range reduction has no branch for an angle below minus a
// quarter turn because the argument cannot be negative: it comes out of an
// unsigned word.
__attribute__((naked)) long double SineOfPackedAngle(unsigned short /*angle*/) {
    // Keep the incoming DWORD write and the original x87 register sequence.
    // Reordering equal-valued polynomial terms changes live operands at an
    // unmasked exception. GAS fsubrp below encodes Intel fsubp st(5),st.
    __asm__ __volatile__(
        "movzwl 4(%esp), %eax\n\t"  // 0x0045DB30
        "movl %eax, 4(%esp)\n\t"  // 0x0045DB35
        "fildl 4(%esp)\n\t"  // 0x0045DB39
        "fmuls " NFS_ASM_AT(sharedRadiansPerAngleUnit, +0x0, 0x008941f4) "\n\t"  // 0x0045DB3D
        "flds " NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "\n\t"  // 0x0045DB43
        "fld %st(1)\n\t"  // 0x0045DB49
        "fcomps " NFS_ASM_AT(rdata_0089421C, +0x0, 0x0089421c) "\n\t"  // 0x0045DB4B
        "fnstsw %ax\n\t"  // 0x0045DB51
        "testb $1, %ah\n\t"  // 0x0045DB53
        "jne 1f\n\t"  // 0x0045DB56
        "fxch %st(1)\n\t"  // 0x0045DB58
        "fsubs " NFS_ASM_AT(rdata_00894218, +0x0, 0x00894218) "\n\t"  // 0x0045DB5A
        "fxch %st(1)\n\t"  // 0x0045DB60
        "jmp 2f\n\t"  // 0x0045DB62
        "1: fld %st(1)\n\t"  // 0x0045DB64
        "fcomps " NFS_ASM_AT(sharedHalfPi, +0x0, 0x00891654) "\n\t"  // 0x0045DB66
        "fnstsw %ax\n\t"  // 0x0045DB6C
        "testb $1, %ah\n\t"  // 0x0045DB6E
        "jne 2f\n\t"  // 0x0045DB71
        "fstp %st(0)\n\t"  // 0x0045DB73
        "fsubs " NFS_ASM_AT(rdata_00894214, +0x0, 0x00894214) "\n\t"  // 0x0045DB75
        "flds " NFS_ASM_AT(earlySharedFloatNegativeOne, +0x0, 0x00890da8) "\n\t"  // 0x0045DB7B
        "2: fld %st(1)\n\t"  // 0x0045DB81
        "fmul %st(2), %st\n\t"  // 0x0045DB83
        "fld %st(0)\n\t"  // 0x0045DB85
        "fmul %st(3), %st\n\t"  // 0x0045DB87
        "fld %st(0)\n\t"  // 0x0045DB89
        "fmul %st(2), %st\n\t"  // 0x0045DB8B
        "fld %st(0)\n\t"  // 0x0045DB8D
        "fmul %st(3), %st\n\t"  // 0x0045DB8F
        "fxch %st(2)\n\t"  // 0x0045DB91
        "fmuls " NFS_ASM_AT(sharedFloatOneSixth, +0x0, 0x00894210) "\n\t"  // 0x0045DB93
        "fsubrp %st, %st(5)\n\t"  // 0x0045DB99
        "fld %st(0)\n\t"  // 0x0045DB9B
        "fmuls " NFS_ASM_AT(rdata_0089420C, +0x0, 0x0089420c) "\n\t"  // 0x0045DB9D
        "faddp %st, %st(5)\n\t"  // 0x0045DBA3
        "fld %st(1)\n\t"  // 0x0045DBA5
        "fmuls " NFS_ASM_AT(rdata_00894208, +0x0, 0x00894208) "\n\t"  // 0x0045DBA7
        "fsubrp %st, %st(5)\n\t"  // 0x0045DBAD
        "fxch %st(1)\n\t"  // 0x0045DBAF
        "fmul %st(2), %st\n\t"  // 0x0045DBB1
        "fmuls " NFS_ASM_AT(rdata_00894204, +0x0, 0x00894204) "\n\t"  // 0x0045DBB3
        "faddp %st, %st(4)\n\t"  // 0x0045DBB9
        "fxch %st(3)\n\t"  // 0x0045DBBB
        "fmul %st(2), %st\n\t"  // 0x0045DBBD
        "fstp %st(3)\n\t"  // 0x0045DBBF
        "fstp %st(0)\n\t"  // 0x0045DBC1
        "fstp %st(0)\n\t"  // 0x0045DBC3
        "ret");  // 0x0045DBC5
    __builtin_unreachable();
}

} // namespace nfs::math

NFS_BIND_CODE(0x0045db30, nfs::math::SineOfPackedAngle);
NFS_DIAGNOSTIC_CODE(0x0045db30, nfs::math::SineOfPackedAngle);
#else
namespace nfs::math {

// 0x0045DB30 uses binary32 coefficients even when computing at wider precision.
double SineOfPackedAngle(unsigned short angle) {
    return WithPrecision([&]<class Real>() -> double {
        Real x = angle * static_cast<Real>(0.0000958738f);
        Real sign = 1.0;
        if (x >= 4.712389f) {
            x -= 6.2831855f;
        } else if (x >= 1.5707964f) {
            x -= 3.1415927f;
            sign = -1.0;
        }
        const Real square = x * x;
        const Real cube = square * x;
        const Real fifth = cube * square;
        const Real seventh = fifth * square;
        Real value = x - cube * 0.16666667f;
        value += fifth * 0.008333334f;
        value -= seventh * 0.0001984127f;
        value += (seventh * square) * 0.0000027557319f;
        return value * sign;
    });
}

} // namespace nfs::math
#endif
