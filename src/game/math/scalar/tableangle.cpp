#if defined(__x86_64__)
#include "game/math/scalar/tableangle.h"
#include "game/math/scalar/sine.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/math/scalar/near_zero.h"
#include <bit>
#include <cmath>
namespace nfs::math {
namespace angle_tables {
const unsigned short kArcTangentSamples[260] = {
    0x0000, 0x0029, 0x0051, 0x007a, 0x00a3, 0x00cc, 0x00f4, 0x011d,
    0x0146, 0x016f, 0x0197, 0x01c0, 0x01e9, 0x0211, 0x023a, 0x0262,
    0x028b, 0x02b4, 0x02dc, 0x0305, 0x032d, 0x0356, 0x037e, 0x03a7,
    0x03cf, 0x03f7, 0x0420, 0x0448, 0x0470, 0x0499, 0x04c1, 0x04e9,
    0x0511, 0x0539, 0x0561, 0x0589, 0x05b1, 0x05d9, 0x0601, 0x0629,
    0x0651, 0x0678, 0x06a0, 0x06c8, 0x06ef, 0x0717, 0x073e, 0x0766,
    0x078d, 0x07b5, 0x07dc, 0x0803, 0x082a, 0x0851, 0x0878, 0x089f,
    0x08c6, 0x08ed, 0x0914, 0x093b, 0x0961, 0x0988, 0x09ae, 0x09d5,
    0x09fb, 0x0a22, 0x0a48, 0x0a6e, 0x0a94, 0x0aba, 0x0ae0, 0x0b06,
    0x0b2c, 0x0b51, 0x0b77, 0x0b9d, 0x0bc2, 0x0be7, 0x0c0d, 0x0c32,
    0x0c57, 0x0c7c, 0x0ca1, 0x0cc6, 0x0ceb, 0x0d10, 0x0d34, 0x0d59,
    0x0d7d, 0x0da2, 0x0dc6, 0x0dea, 0x0e0f, 0x0e33, 0x0e56, 0x0e7a,
    0x0e9e, 0x0ec2, 0x0ee5, 0x0f09, 0x0f2c, 0x0f50, 0x0f73, 0x0f96,
    0x0fb9, 0x0fdc, 0x0fff, 0x1021, 0x1044, 0x1067, 0x1089, 0x10ab,
    0x10ce, 0x10f0, 0x1112, 0x1134, 0x1156, 0x1177, 0x1199, 0x11bb,
    0x11dc, 0x11fd, 0x121f, 0x1240, 0x1261, 0x1282, 0x12a3, 0x12c3,
    0x12e4, 0x1305, 0x1325, 0x1345, 0x1366, 0x1386, 0x13a6, 0x13c6,
    0x13e6, 0x1405, 0x1425, 0x1444, 0x1464, 0x1483, 0x14a2, 0x14c1,
    0x14e0, 0x14ff, 0x151e, 0x153d, 0x155b, 0x157a, 0x1598, 0x15b7,
    0x15d5, 0x15f3, 0x1611, 0x162f, 0x164c, 0x166a, 0x1688, 0x16a5,
    0x16c2, 0x16e0, 0x16fd, 0x171a, 0x1737, 0x1754, 0x1770, 0x178d,
    0x17aa, 0x17c6, 0x17e2, 0x17fe, 0x181b, 0x1837, 0x1853, 0x186e,
    0x188a, 0x18a6, 0x18c1, 0x18dd, 0x18f8, 0x1913, 0x192e, 0x1949,
    0x1964, 0x197f, 0x199a, 0x19b4, 0x19cf, 0x19e9, 0x1a04, 0x1a1e,
    0x1a38, 0x1a52, 0x1a6c, 0x1a86, 0x1a9f, 0x1ab9, 0x1ad3, 0x1aec,
    0x1b05, 0x1b1f, 0x1b38, 0x1b51, 0x1b6a, 0x1b83, 0x1b9c, 0x1bb4,
    0x1bcd, 0x1be5, 0x1bfe, 0x1c16, 0x1c2e, 0x1c46, 0x1c5e, 0x1c76,
    0x1c8e, 0x1ca6, 0x1cbe, 0x1cd5, 0x1ced, 0x1d04, 0x1d1b, 0x1d33,
    0x1d4a, 0x1d61, 0x1d78, 0x1d8e, 0x1da5, 0x1dbc, 0x1dd3, 0x1de9,
    0x1dff, 0x1e16, 0x1e2c, 0x1e42, 0x1e58, 0x1e6e, 0x1e84, 0x1e9a,
    0x1eb0, 0x1ec5, 0x1edb, 0x1ef0, 0x1f06, 0x1f1b, 0x1f30, 0x1f45,
    0x1f5a, 0x1f6f, 0x1f84, 0x1f99, 0x1fae, 0x1fc3, 0x1fd7, 0x1fec,
    0x2000, 0x2000, 0x0000, 0x0000,
};
static_assert(sizeof(kArcTangentSamples) == 0x208);
}  // namespace angle_tables
int TableAngle(float a, float b) {
    return WithPrecision([&]<class Real>() -> int {
        unsigned quadrant = 0;
        if (a < 0.0f) { a = -a; quadrant = 1; }
        if (b < 0.0f) { b = -b; quadrant ^= 3u; }
        const auto* table = angle_tables::ArcTangentSamples();
        unsigned angle;
        if (a > b || b > a) {
            const bool firstLarger = a > b;
            const Real ratio = firstLarger ? Real(b) / a : Real(a) / b;
            const auto scaled = static_cast<unsigned>(IntegerConversion::ToInt64(ratio * 65536.0));
            const unsigned index = scaled >> 8;
            const unsigned low = table[index];
            const unsigned step = ((table[index + 1] - low) * (scaled & 0xffu)) >> 8;
            angle = firstLarger ? low + step : 0x4000u - low - step;
        } else {
            // Unordered compares take the same equal branch as the i686 leaf.
            angle = b == 0.0f ? 0u : 0x2000u;
        }
        switch (quadrant) {
            case 0: return static_cast<int>(angle);
            case 1: return static_cast<int>(0x8000u - angle);
            case 2: return static_cast<int>(0x8000u + angle);
            default: return -static_cast<int>(angle);
        }
    });
}
Calculation TableAngleScrubbed(float first, float second) {
    const float a = std::fabs(second) > nearZeroThreshold ? second : 0.0f;
    const float b = std::fabs(first) > nearZeroThreshold ? first : 0.0f;
    const short angle = static_cast<short>(TableAngle(a, b));
    return double(angle) * 0x1p-16;
}
Calculation TableAngleDegreesFromWords(unsigned first, unsigned second) {
    return TableAngleScrubbed(std::bit_cast<float>(first), std::bit_cast<float>(second)) * 360.0;
}
Calculation SineOfRadians(float radians) {
    return WithPrecision([&]<class Real>() -> Calculation {
        const auto angle = IntegerConversion::ToInt64(Real(radians) * Real(10430.378f));
        return SineOfPackedAngle(static_cast<unsigned short>(angle));
    });
}
}

#else
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/math/scalar/fixed_point16_scale.h"
#include "game/math/scalar/tableangle.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"
#include "game/math/scalar/sine.h"
#include "game/math/scalar/integer_conversion_x87.h"
#include "game/math/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Four leaves around one arctangent table.
//
// The table at 0x008ECB70 holds atan(i/256) for i = 0..256 as unsigned
// 16-bit binary angles -- 0x4000 is a quarter turn, t[256] is exactly
// 0x2000, an eighth. TableAngle folds the two signs into a quadrant after
// looking the ratio up; TableAngleScrubbed zeroes tiny and NaN inputs
// first and answers in fractions of a turn; SineOfRadians reduces radians
// into the packed-angle sine's word. NormaliseIntoGated shares the file for
// want of a better home: it is the same layer of leaf math.
//
// The helpers all go BY NAME -- SquareRootRaw, SineOfPackedAngle and
// TableAngle live at replaced addresses, and OriginalAt on a replaced
// address comes straight back to us. TableAngle calls the restored CRT
// _ftol (0x007C4B80) with ST0 under the caller's control word; its integer
// store is 64 bits even when only the low word is consumed.

namespace nfs::math {

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
namespace angle_tables {
const unsigned short kArcTangentSamples[260] = {
    0x0000, 0x0029, 0x0051, 0x007a, 0x00a3, 0x00cc, 0x00f4, 0x011d,
    0x0146, 0x016f, 0x0197, 0x01c0, 0x01e9, 0x0211, 0x023a, 0x0262,
    0x028b, 0x02b4, 0x02dc, 0x0305, 0x032d, 0x0356, 0x037e, 0x03a7,
    0x03cf, 0x03f7, 0x0420, 0x0448, 0x0470, 0x0499, 0x04c1, 0x04e9,
    0x0511, 0x0539, 0x0561, 0x0589, 0x05b1, 0x05d9, 0x0601, 0x0629,
    0x0651, 0x0678, 0x06a0, 0x06c8, 0x06ef, 0x0717, 0x073e, 0x0766,
    0x078d, 0x07b5, 0x07dc, 0x0803, 0x082a, 0x0851, 0x0878, 0x089f,
    0x08c6, 0x08ed, 0x0914, 0x093b, 0x0961, 0x0988, 0x09ae, 0x09d5,
    0x09fb, 0x0a22, 0x0a48, 0x0a6e, 0x0a94, 0x0aba, 0x0ae0, 0x0b06,
    0x0b2c, 0x0b51, 0x0b77, 0x0b9d, 0x0bc2, 0x0be7, 0x0c0d, 0x0c32,
    0x0c57, 0x0c7c, 0x0ca1, 0x0cc6, 0x0ceb, 0x0d10, 0x0d34, 0x0d59,
    0x0d7d, 0x0da2, 0x0dc6, 0x0dea, 0x0e0f, 0x0e33, 0x0e56, 0x0e7a,
    0x0e9e, 0x0ec2, 0x0ee5, 0x0f09, 0x0f2c, 0x0f50, 0x0f73, 0x0f96,
    0x0fb9, 0x0fdc, 0x0fff, 0x1021, 0x1044, 0x1067, 0x1089, 0x10ab,
    0x10ce, 0x10f0, 0x1112, 0x1134, 0x1156, 0x1177, 0x1199, 0x11bb,
    0x11dc, 0x11fd, 0x121f, 0x1240, 0x1261, 0x1282, 0x12a3, 0x12c3,
    0x12e4, 0x1305, 0x1325, 0x1345, 0x1366, 0x1386, 0x13a6, 0x13c6,
    0x13e6, 0x1405, 0x1425, 0x1444, 0x1464, 0x1483, 0x14a2, 0x14c1,
    0x14e0, 0x14ff, 0x151e, 0x153d, 0x155b, 0x157a, 0x1598, 0x15b7,
    0x15d5, 0x15f3, 0x1611, 0x162f, 0x164c, 0x166a, 0x1688, 0x16a5,
    0x16c2, 0x16e0, 0x16fd, 0x171a, 0x1737, 0x1754, 0x1770, 0x178d,
    0x17aa, 0x17c6, 0x17e2, 0x17fe, 0x181b, 0x1837, 0x1853, 0x186e,
    0x188a, 0x18a6, 0x18c1, 0x18dd, 0x18f8, 0x1913, 0x192e, 0x1949,
    0x1964, 0x197f, 0x199a, 0x19b4, 0x19cf, 0x19e9, 0x1a04, 0x1a1e,
    0x1a38, 0x1a52, 0x1a6c, 0x1a86, 0x1a9f, 0x1ab9, 0x1ad3, 0x1aec,
    0x1b05, 0x1b1f, 0x1b38, 0x1b51, 0x1b6a, 0x1b83, 0x1b9c, 0x1bb4,
    0x1bcd, 0x1be5, 0x1bfe, 0x1c16, 0x1c2e, 0x1c46, 0x1c5e, 0x1c76,
    0x1c8e, 0x1ca6, 0x1cbe, 0x1cd5, 0x1ced, 0x1d04, 0x1d1b, 0x1d33,
    0x1d4a, 0x1d61, 0x1d78, 0x1d8e, 0x1da5, 0x1dbc, 0x1dd3, 0x1de9,
    0x1dff, 0x1e16, 0x1e2c, 0x1e42, 0x1e58, 0x1e6e, 0x1e84, 0x1e9a,
    0x1eb0, 0x1ec5, 0x1edb, 0x1ef0, 0x1f06, 0x1f1b, 0x1f30, 0x1f45,
    0x1f5a, 0x1f6f, 0x1f84, 0x1f99, 0x1fae, 0x1fc3, 0x1fd7, 0x1fec,
    0x2000, 0x2000, 0x0000, 0x0000,
};
static_assert(sizeof(kArcTangentSamples) == 0x208);
}  // namespace angle_tables
#endif


namespace {

inline float Absolute(float value) {
    float result;
    __asm__("fabs" : "=t"(result) : "0"(value));
    return result;
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

// Keeps the value at x87 stack width where the original never rounds it --
// the same reason and the same shape as in scalar.cpp.
inline long double Wide(float value) { return value; }

}  // namespace

// 0x005C5E80: cdecl, one float word, the unrounded root in ST(0).


// 0x0045DED0. Angle of (b against a) as a signed 16-bit binary angle in
// eax. The ratio of the smaller magnitude to the larger is scaled by 65536
// and truncated; the top byte indexes the table, the low byte interpolates
// linearly between neighbours (the ratio is strictly below one, so the
// index tops out at 255 and t[256] is the highest word ever read). Equal
// magnitudes take the exact 45 degrees, both-zero takes zero, and the
// quadrant is folded in last from the two signs. Minus zero is not
// negative on either side.
//
// A NaN never reaches the division on either side: both fcom masks send
// unordered into the equal branch, which is exactly where the C
// comparisons drop it, so a NaN answers 0x2000 in quadrant zero here and
// there alike.
//
// One narrowing, stated: with both inputs non-negative the original
// answers through `mov ax,cx` and the TOP HALF of eax is whatever the
// path left there. TableAngleScrubbed below consumes only ax. Keep the
// existing int signature while retaining the exact word left in eax.
// The low half is the angle; quadrant zero retains the path's upper half,
// including entry eax on the equal/zero/NaN path.
int TableAngle(float a, float b) {
    int answer;
    // The compare-only quadrant-zero path retains entry eax's upper word.
    asm volatile("" : "=a"(answer) : : "memory");
    void (*const crt)() = ::nfs::math::LoadX87TruncationEntry();
    const auto* const table = angle_tables::ArcTangentSamples();
    // Keep both comparison paths, memory re-reads and the live second
    // operand across the original ST0 -> EDX:EAX CRT call. A C++ cast
    // changes the control word and emits a 32-bit integer store instead.
    asm volatile(
        "flds %[first]\n\t"
        "fcomps %[zero]\n\t"
        "xorl %%esi, %%esi\n\t"
        "fnstsw %%ax\n\t"
        "testb $5, %%ah\n\t"
        "jp 1f\n\t"
        "flds %[first]\n\t"
        "movl $1, %%esi\n\t"
        "fchs\n\t"
        "fstps %[first]\n\t"
        "1: flds %[second]\n\t"
        "fcoms %[zero]\n\t"
        "fnstsw %%ax\n\t"
        "testb $5, %%ah\n\t"
        "jp 2f\n\t"
        "xorl $3, %%esi\n\t"
        "fchs\n\t"
        "2: flds %[first]\n\t"
        "fcomp %%st(1)\n\t"
        "fnstsw %%ax\n\t"
        "testb $0x41, %%ah\n\t"
        "jne 3f\n\t"
        "fdivs %[first]\n\t"
        "fmuls %[scale]\n\t"
        "call *%[crt]\n\t"
        "movl %%eax, %%ecx\n\t"
        "sarl $8, %%ecx\n\t"
        "leal (%[table], %%ecx, 2), %%ecx\n\t"
        "xorl %%edx, %%edx\n\t"
        "movw (%%ecx), %%dx\n\t"
        "movzwl 2(%%ecx), %%ecx\n\t"
        "movzwl %%dx, %%edi\n\t"
        "subl %%edi, %%ecx\n\t"
        "andl $0xff, %%eax\n\t"
        "imull %%eax, %%ecx\n\t"
        "sarl $8, %%ecx\n\t"
        "addl %%edx, %%ecx\n\t"
        "jmp 6f\n\t"
        "3: fcoms %[first]\n\t"
        "fnstsw %%ax\n\t"
        "testb $0x41, %%ah\n\t"
        "jne 4f\n\t"
        "flds %[first]\n\t"
        "fdiv %%st(1), %%st\n\t"
        "fmuls %[scale]\n\t"
        "call *%[crt]\n\t"
        "fstp %%st(0)\n\t"
        "movl %%eax, %%edx\n\t"
        "sarl $8, %%edx\n\t"
        "movzwl 2(%[table], %%edx, 2), %%edi\n\t"
        "leal (%[table], %%edx, 2), %%ecx\n\t"
        "movw (%%ecx), %%dx\n\t"
        "movzwl %%dx, %%ecx\n\t"
        "subl %%ecx, %%edi\n\t"
        "andl $0xff, %%eax\n\t"
        "imull %%eax, %%edi\n\t"
        "sarl $8, %%edi\n\t"
        "movl $0x4000, %%ecx\n\t"
        "subl %%edi, %%ecx\n\t"
        "subl %%edx, %%ecx\n\t"
        "jmp 6f\n\t"
        "4: flds %[zero]\n\t"
        "fxch %%st(1)\n\t"
        "fucompp\n\t"
        "fnstsw %%ax\n\t"
        "testb $0x44, %%ah\n\t"
        "jp 5f\n\t"
        "xorl %%ecx, %%ecx\n\t"
        "jmp 6f\n\t"
        "5: movl $0x2000, %%ecx\n\t"
        "6: testl %%esi, %%esi\n\t"
        "jne 7f\n\t"
        "movw %%cx, %%ax\n\t"
        "jmp 10f\n\t"
        "7: cmpl $3, %%esi\n\t"
        "jne 8f\n\t"
        "movl %%ecx, %%eax\n\t"
        "negl %%eax\n\t"
        "jmp 10f\n\t"
        "8: cmpl $1, %%esi\n\t"
        "jne 9f\n\t"
        "movl $0x8000, %%eax\n\t"
        "subl %%ecx, %%eax\n\t"
        "jmp 10f\n\t"
        "9: leal 0x8000(%%ecx), %%eax\n\t"
        "10:"
        : "+&a"(answer), [first] "+m"(a)
        : [second] "m"(b), [crt] "r"(crt), [table] "r"(table),
          [zero] "m"(*reinterpret_cast<const float*>(NFS_AT_INT(sharedFloatZero))),
          [scale] "m"(*reinterpret_cast<const float*>(::nfs::math::FixedPoint16ScaleAddress()))
        : "ecx", "edx", "esi", "edi", "cc", "memory", "st", "st(1)",
          "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return answer;
}

// 0x005CB5D0. The same table angle with the inputs scrubbed first:
// anything at or below 1e-6 in magnitude -- NaN included -- goes in as
// zero, and the arguments go down SWAPPED, second first. The 16-bit answer
// is sign-extended and scaled by 1/65536: a fraction of a full turn in
// [-0.5, 0.5). The scrub keeps the original value, not its magnitude.
long double TableAngleScrubbed(float first, float second) {
    unsigned a, b;
    // The original scrubs second before first with two loads per input;
    // keep its status-word tests and retain the signed raw word on success.
    asm volatile(
        "flds %[second]\n\t"
        "fcomps %[zero]\n\t"
        "flds %[second]\n\t"
        "fnstsw %%ax\n\t"
        "testb $5, %%ah\n\t"
        "jp 1f\n\t"
        "fchs\n\t"
        "1: fcomps %[gate]\n\t"
        "fnstsw %%ax\n\t"
        "testb $0x41, %%ah\n\t"
        "jne 2f\n\t"
        "movl %[second], %[a]\n\t"
        "jmp 3f\n\t"
        "2: movl $0, %[a]\n\t"
        "3: flds %[first]\n\t"
        "fcomps %[zero]\n\t"
        "flds %[first]\n\t"
        "fnstsw %%ax\n\t"
        "testb $5, %%ah\n\t"
        "jp 4f\n\t"
        "fchs\n\t"
        "4: fcomps %[gate]\n\t"
        "fnstsw %%ax\n\t"
        "testb $0x41, %%ah\n\t"
        "jne 5f\n\t"
        "movl %[first], %[b]\n\t"
        "jmp 6f\n\t"
        "5: movl $0, %[b]\n\t"
        "6:"
        : [a] "=&r"(a), [b] "=&r"(b)
        : [first] "m"(first), [second] "m"(second),
          [zero] "m"(*reinterpret_cast<const float*>(NFS_AT_INT(sharedFloatZero))),
          [gate] "m"(*reinterpret_cast<const float*>(NFS_AT_INT(rdata_008A2F9C)))
        : "eax", "st", "cc", "memory");
    // These are observable writes to this incoming stack parameter in the
    // original: the first scrubbed raw word, then the signed AX response.
    asm volatile("movl %[word], %[second]"
                 : [second] "+m"(second)
                 : [word] "r"(b)
                 : "memory");
    volatile unsigned aWord = a;
    volatile unsigned bWord = b;
    using TableAngleFn = int(float, float);
    TableAngleFn* volatile angle = &TableAngle;
    const int signedWord = static_cast<short>(
        angle(__builtin_bit_cast(float, aWord), __builtin_bit_cast(float, bWord)));
    long double result;
    asm volatile("movl %[word], %[second]\n\t"
                 "fildl %[second]\n\t"
                 "fmuls %[scale]"
                 : "=t"(result), [second] "+m"(second)
                 : [word] "r"(signedWord),
                   [scale] "m"(*reinterpret_cast<const float*>(NFS_AT_INT(sharedFixed16Unit)))
                 : "memory");
    return result;
}

// 0x006678F0. The suspension passes two raw float words. The forwarded
// stack packet remains live through the scale multiply, and ST0 is wide.
__attribute__((naked, noipa))
long double TableAngleDegreesFromWords(unsigned, unsigned) {
    asm volatile("movl 8(%%esp),%%eax\n\tmovl 4(%%esp),%%ecx\n\t"
                 "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P[angle]\n\t"
                 "fmuls " NFS_ASM_AT(sharedDegreesPerTurn, +0x0, 0x00890960) "\n\t"  // 0x00890960
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
                 : : [angle] "i"(&TableAngleScrubbed) : "eax", "ecx", "memory");
}

// 0x0045DBD0. Sine of an angle in radians, through the packed-angle sine:
// scale by 65536 over two pi, truncate toward zero and keep the low
// sixteen bits. _ftol uses `fistp QWORD PTR` at 0x007C4B8F: finite
// products outside int32 still carry a meaningful low word. An off-range
// or NaN product yields the 64-bit indefinite integer, whose low word is zero.
__attribute__((naked)) long double SineOfRadians(float /*radians*/) {
    // ST0 _ftol input, both writes to the caller's argument word and the
    // tail transfer require the original five-instruction ABI boundary.
    __asm__ __volatile__(
        "flds 4(%esp)\n\t"
        "fmuls " NFS_ASM_AT(sharedAngleUnitsPerRadian, +0x0, 0x008941f0) "\n\t"  // 0x008941F0
        "call " NFS_ASM_TRUNCATE_X87 "\n\t"   // 0x007C4B80
        "movl %eax, 4(%esp)\n\t"
        "jmp " NFS_ASM_CODE(4578096));             // 0x0045DB30
    __builtin_unreachable();
}

}  // namespace nfs::math

NFS_BIND_CODE(0x0045ded0, nfs::math::TableAngle);
NFS_DIAGNOSTIC_CODE(0x0045ded0, nfs::math::TableAngle);
NFS_BIND_CODE(0x005cb5d0, nfs::math::TableAngleScrubbed);
NFS_DIAGNOSTIC_CODE(0x005cb5d0, nfs::math::TableAngleScrubbed);
NFS_BIND_CODE(0x006678f0, nfs::math::TableAngleDegreesFromWords);
NFS_DIAGNOSTIC_CODE(0x006678f0, nfs::math::TableAngleDegreesFromWords);
NFS_BIND_CODE(0x0045dbd0, nfs::math::SineOfRadians);
NFS_DIAGNOSTIC_CODE(0x0045dbd0, nfs::math::SineOfRadians);

// Bare-jmp twins: one five-byte jump each, straight onto the three above.
NFS_BIND_CODE(0x004101f0, nfs::math::NormaliseIntoGated);
NFS_DIAGNOSTIC_CODE(0x004101f0, nfs::math::NormaliseIntoGated);
NFS_BIND_CODE(0x004692c0, nfs::math::TableAngle);
NFS_DIAGNOSTIC_CODE(0x004692c0, nfs::math::TableAngle);
NFS_BIND_CODE(0x00444e30, nfs::math::TableAngleScrubbed);
NFS_DIAGNOSTIC_CODE(0x00444e30, nfs::math::TableAngleScrubbed);

#endif
