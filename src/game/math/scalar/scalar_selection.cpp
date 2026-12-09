#include "game/math/scalar/scalar_selection.h"

#if defined(__i386__)
#include "core/hook.h"
#else
#include <bit>
#include <cstdint>
#include <xmmintrin.h>
#endif

namespace nfs::math {

#if defined(__i386__)
bool OrderedFloatLess(float left, float right) { return left < right; }

// 0x00401DC0: load left, compare the right memory operand, load result.
// Keep this order even when invalid/denormal exceptions are unmasked.
__attribute__((naked)) float Larger(float, float) {
    asm volatile(
        "flds 4(%esp)\n\t"
        "fcomps 8(%esp)\n\t"
        "fnstsw %ax\n\t"
        "testb $0x41, %ah\n\t"
        "jne 1f\n\t"
        "flds 4(%esp)\n\t"
        "ret\n\t"
        "1: flds 8(%esp)\n\t"
        "ret");
}

__attribute__((naked)) float Smaller(float, float) {
    asm volatile(
        "flds 4(%esp)\n\t"
        "fcomps 8(%esp)\n\t"
        "fnstsw %ax\n\t"
        "testb $5, %ah\n\t"
        "jp 1f\n\t"
        "flds 4(%esp)\n\t"
        "ret\n\t"
        "1: flds 8(%esp)\n\t"
        "ret");
}
#else
namespace {
float LoadFloat(float value) {
    const auto bits = std::bit_cast<std::uint32_t>(value);
    const auto magnitude = bits & 0x7fffffffu;
    const bool subnormal = magnitude != 0u && magnitude < 0x00800000u;
    const bool signalling = magnitude > 0x7f800000u && (bits & 0x00400000u) == 0u;
    if (subnormal || signalling) {
        // FLD32 raises denormal on a subnormal and quiets an SNaN. ADDSS
        // with +0 has those same effects for these operands, without an
        // extra rounding/inexact exception. Native callers require DAZ/FTZ clear.
        volatile float loaded = _mm_cvtss_f32(
            _mm_add_ss(_mm_set_ss(value), _mm_setzero_ps()));
        return loaded;
    }
    return value;
}
}

bool OrderedFloatLess(float left, float right) {
    left = LoadFloat(left);
    return _mm_comigt_ss(_mm_set_ss(right), _mm_set_ss(left));
}

float Larger(float left, float right) {
    left = LoadFloat(left);
    volatile int greater = _mm_comigt_ss(_mm_set_ss(left), _mm_set_ss(right));
    return LoadFloat(greater ? left : right);
}

float Smaller(float left, float right) {
    // The original loads left, compares the right memory operand, then loads
    // its chosen result. Preserve that sequence for NaNs and denormal flags.
    left = LoadFloat(left);
    // COMISS signals for quiet NaNs too. Reverse greater-than because using
    // COMISS's CF alone would incorrectly accept unordered as less-than.
    volatile int less = _mm_comigt_ss(_mm_set_ss(right), _mm_set_ss(left));
    return LoadFloat(less ? left : right);
}
#endif

}  // namespace nfs::math

#if defined(__i386__)
NFS_BIND_CODE(0x00401dc0, nfs::math::Larger);
NFS_DIAGNOSTIC_CODE(0x00401dc0, nfs::math::Larger);
NFS_BIND_CODE(0x00402000, nfs::math::Larger);
NFS_DIAGNOSTIC_CODE(0x00402000, nfs::math::Larger);
NFS_BIND_CODE(0x00401290, nfs::math::Larger);
NFS_DIAGNOSTIC_CODE(0x00401290, nfs::math::Larger);
NFS_BIND_CODE(0x00469360, nfs::math::Larger);
NFS_DIAGNOSTIC_CODE(0x00469360, nfs::math::Larger);
NFS_BIND_CODE(0x00401da0, nfs::math::Smaller);
NFS_DIAGNOSTIC_CODE(0x00401da0, nfs::math::Smaller);
NFS_BIND_CODE(0x00402020, nfs::math::Smaller);
NFS_DIAGNOSTIC_CODE(0x00402020, nfs::math::Smaller);
NFS_BIND_CODE(0x00469380, nfs::math::Smaller);
NFS_DIAGNOSTIC_CODE(0x00469380, nfs::math::Smaller);
#endif
