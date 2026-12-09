#if defined(__x86_64__)
#include "game/math/scalar/fixedangle.h"
#include <bit>
namespace nfs::math {
int FixATan2_45e0d0(int y, int x) {
    unsigned quadrant = 0;
    unsigned vertical = std::bit_cast<unsigned>(y);
    if (y < 0) { quadrant = 1; vertical = 0u - vertical; }
    unsigned horizontal = std::bit_cast<unsigned>(x);
    if (x < 0) { quadrant ^= 3u; horizontal = 0u - horizontal; }
    const int across = std::bit_cast<int>(vertical);
    const int along = std::bit_cast<int>(horizontal);
    unsigned angle;
    if (across <= (along >> 14)) angle = 0x4000u;
    else {
        unsigned ratio;
        if (across == 0) ratio = along == 0 ? 0u : 0x7fffffffu + unsigned(along <= 0);
        else {
            const long long product = static_cast<long long>(0x7fffffff / across) * along;
            ratio = static_cast<unsigned>(product >> 16) << 1;
        }
        angle = unsigned(bFixATan(std::bit_cast<int>(ratio))) & 0xffffu;
    }
    unsigned result;
    switch (quadrant) {
        case 0: result = angle; break;
        case 1: result = 0x8000u - angle; break;
        case 2: result = angle - 0x8000u; break;
        default: result = 0u - angle; break;
    }
    return std::bit_cast<int>(result);
}
}

#else
#include "game/runtime/integer_shifts.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/math/scalar/fixedangle.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



namespace nfs::math {

// 0x0045E0D0, 138 bytes. bFixATan2(y, x) on 16-bit angles: the quadrant
// is 1 for a negative y, xor 3 for a negative x, and both are made
// non-negative by a wrapping negation (INT_MIN stays negative, as in the
// original). While |y| is not above |x| >> 14 (arithmetic) the angle is
// 0x4000. Otherwise the ratio word is, for |y| = 0, 0 when |x| is 0 and
// else 0x7FFFFFFF plus (|x| <= 0); for |y| > 0 the signed 64-bit product
// (0x7FFFFFFF / |y|) * |x| shifted right by 16 through _allshr
// (0x007C66A0, edx:eax by cl) and doubled. bFixATan (0x0045E030, cdecl)
// turns it into an angle, taken as its low 16 bits. The quadrant then
// answers the angle, 0x8000 minus it, it minus 0x8000, or minus it, as a
// full word. Cdecl.
int FixATan2_45e0d0(int y, int x) {
    unsigned replyEdx;
    asm volatile("" : "=d"(replyEdx) : : "memory");
    unsigned quadrant = 0;
    unsigned vertical = __builtin_bit_cast(unsigned, y);
    if (y < 0) {
        quadrant = 1;
        vertical = 0u - vertical;
    }
    unsigned horizontal = __builtin_bit_cast(unsigned, x);
    if (x < 0) {
        quadrant ^= 3u;
        horizontal = 0u - horizontal;
    }
    const int across = __builtin_bit_cast(int, vertical);
    const int along = __builtin_bit_cast(int, horizontal);
    unsigned angle;
    if (across <= (along >> 14)) {
        angle = 0x4000u;
    } else {
        unsigned ratio;
        if (across == 0) {
            ratio = along == 0 ? 0u : 0x7fffffffu + (along <= 0 ? 1u : 0u);
        } else {
            const long long product =
                static_cast<long long>(0x7fffffff / across) * along;
            unsigned low = static_cast<unsigned>(product);
            unsigned high = static_cast<unsigned>(
                static_cast<unsigned long long>(product) >> 32);
            unsigned count = (horizontal & 0xffffff00u) | 0x10u;
            asm volatile("call " NFS_ASM_CODE(8152736) "\n\t"
                         "shll $1, %%eax"
                         : "+a"(low), "+d"(high), "+c"(count)
                         : : "cc", "memory");
            ratio = low;
        }
        unsigned replyEcx;
        // The successor consumes a raw stack word and returns its fraction
        // in EDX. Keep that reply instead of allocating a new scratch there.
        asm volatile("pushl %%eax\n\t"
                     "call " NFS_ASM_CODE(4579376) "\n\t"
                     "addl $4, %%esp"
                     : "+a"(ratio), "=d"(replyEdx), "=c"(replyEcx)
                     : : "cc", "memory");
        angle = ratio & 0xffffu;
    }
    unsigned replyEax;
    switch (quadrant) {
        case 0: replyEax = angle; break;
        case 1: replyEax = 0x8000u - angle; break;
        case 2: replyEax = angle - 0x8000u; break;
        default: replyEax = 0u - angle; break;
    }
    asm volatile("" : "+a"(replyEax), "+c"(angle), "+d"(replyEdx)
                 : : "memory");
    return __builtin_bit_cast(int, replyEax);
}

}  // namespace nfs::math

NFS_BIND_CODE(0x0045e0d0, nfs::math::FixATan2_45e0d0);
NFS_DIAGNOSTIC_CODE(0x0045e0d0, nfs::math::FixATan2_45e0d0);

#endif
