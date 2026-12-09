#include "game/math/curves/curve_operands.h"
#if defined(__x86_64__)
#define NFS_CURVE_REAL Real
#else
#define NFS_CURVE_REAL ::nfs::math::Calculation
#endif
#include "game/math/calculation.h"
#if !defined(__x86_64__)
#include "core/original_data/shared/angular_and_sample_constants.h"
#endif
#if !defined(__x86_64__)
#include "core/hook.h"
#endif
#if defined(__i386__)
#include "game/math/scalar/integer_conversion_x87.h"
#endif
#include "game/math/scalar/integer_conversion.h"
#include "core/original.h"

namespace nfs::math {

float TwoPowSixths([[maybe_unused]] float index) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float {
#endif

#if defined(__x86_64__)
    constexpr unsigned words[] = {
        0x3f800000,0x3f8facd6,0x3fa14518,0x3fb504f3,0x3fcb2ff5,0x3fe411f0,
        0x40000000,0x400facd6,0x40214518,0x403504f3,0x404b2ff5,0x406411f0,
        0x40800000,0x408facd6,0x40a14518,0x40b504f3,0x40cb2ff5,0x40e411f0,
        0x41000000,0x410facd6,0x41214518,0x413504f3,0x414b2ff5,0x416411f0,
        0x41800000,0x418facd6,0x41a14518,0x41b504f3,0x41cb2ff5,0x41e411f0,
        0x42000000,0x420facd6,0x42214518,0x423504f3,0x424b2ff5,0x426411f0,0x42800000};
    int slot = IntegerConversion::ToInt32(static_cast<NFS_CURVE_REAL>(index) + ::nfs::math::CurveOperands::IndexBias());
    if (slot < 0) slot = 0;
    if (slot > 36) slot = 36;
    return __builtin_bit_cast(float, words[slot]);
#else
    // Keep the original caller control word and full-width CRT conversion.
    // The local table is published while the rounded index remains on x87.
    asm volatile(
        "subl $0x94, %%esp\n\t"
        "flds 0x98(%%esp)\n\t"
        "movl $0x3f800000, (%%esp)\n\t"
        "fadds " NFS_ASM_AT(cameraCurveHalfRecord, +0x0, 0x00894594) "\n\t"
        "movl $0x3f8facd6, 0x4(%%esp)\n\t"
        "movl $0x3fa14518, 0x8(%%esp)\n\t"
        "movl $0x3fb504f3, 0xc(%%esp)\n\t"
        "movl $0x3fcb2ff5, 0x10(%%esp)\n\t"
        "movl $0x3fe411f0, 0x14(%%esp)\n\t"
        "movl $0x40000000, 0x18(%%esp)\n\t"
        "movl $0x400facd6, 0x1c(%%esp)\n\t"
        "movl $0x40214518, 0x20(%%esp)\n\t"
        "movl $0x403504f3, 0x24(%%esp)\n\t"
        "movl $0x404b2ff5, 0x28(%%esp)\n\t"
        "movl $0x406411f0, 0x2c(%%esp)\n\t"
        "movl $0x40800000, 0x30(%%esp)\n\t"
        "movl $0x408facd6, 0x34(%%esp)\n\t"
        "movl $0x40a14518, 0x38(%%esp)\n\t"
        "movl $0x40b504f3, 0x3c(%%esp)\n\t"
        "movl $0x40cb2ff5, 0x40(%%esp)\n\t"
        "movl $0x40e411f0, 0x44(%%esp)\n\t"
        "movl $0x41000000, 0x48(%%esp)\n\t"
        "movl $0x410facd6, 0x4c(%%esp)\n\t"
        "movl $0x41214518, 0x50(%%esp)\n\t"
        "movl $0x413504f3, 0x54(%%esp)\n\t"
        "movl $0x414b2ff5, 0x58(%%esp)\n\t"
        "movl $0x416411f0, 0x5c(%%esp)\n\t"
        "movl $0x41800000, 0x60(%%esp)\n\t"
        "movl $0x418facd6, 0x64(%%esp)\n\t"
        "movl $0x41a14518, 0x68(%%esp)\n\t"
        "movl $0x41b504f3, 0x6c(%%esp)\n\t"
        "movl $0x41cb2ff5, 0x70(%%esp)\n\t"
        "movl $0x41e411f0, 0x74(%%esp)\n\t"
        "movl $0x42000000, 0x78(%%esp)\n\t"
        "movl $0x420facd6, 0x7c(%%esp)\n\t"
        "movl $0x42214518, 0x80(%%esp)\n\t"
        "movl $0x423504f3, 0x84(%%esp)\n\t"
        "movl $0x424b2ff5, 0x88(%%esp)\n\t"
        "movl $0x426411f0, 0x8c(%%esp)\n\t"
        "movl $0x42800000, 0x90(%%esp)\n\t"
        "call " NFS_ASM_TRUNCATE_X87 "\n\t"
        "testl %%eax, %%eax\n\t"
        "jg 1f\n\t"
        "xorl %%eax, %%eax\n\t"
        "flds (%%esp,%%eax,4)\n\t"
        "addl $0x94, %%esp\n\t"
        "ret\n\t"
        "1: cmpl $0x24, %%eax\n\t"
        "jle 2f\n\t"
        "movl $0x24, %%eax\n\t"
        "2: flds (%%esp,%%eax,4)\n\t"
        "addl $0x94, %%esp\n\t"
        "ret\n\t"
        :
        :
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
#endif

#if defined(__x86_64__)
    });
#endif
}

}  // namespace nfs::math

#if !defined(__x86_64__)
NFS_BIND_CODE(0x0046d680, nfs::math::TwoPowSixths);
#endif
#if !defined(__x86_64__)
NFS_DIAGNOSTIC_CODE(0x0046d680, nfs::math::TwoPowSixths);
#endif
