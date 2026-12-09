#include "game/runtime/integer_shifts.h"
#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



namespace nfs::math {
namespace {

// 0x007C66A0 consumes CL, retaining the upper bytes of ECX. Scale's
// return paths carry that complete word, so use the explicit boundary below.

}  // namespace

// 0x0045D920, 55 bytes. `value` scaled by 0x7FFFFFFF / `divisor` in 16.16:
// the quotient (signed `idiv`) times `value` as a 64-bit signed product,
// shifted right by 16 through _allshr, the low word doubled. A zero
// divisor answers 0 for a zero value, 0x7FFFFFFF for a positive one and
// 0x80000000 otherwise. cdecl, two words, bare `ret`. No caller in the
// image.
int Scale_45d920(int value, int divisor) {
    unsigned entryEdx;
    asm volatile("" : "=d"(entryEdx) : : "memory");
    if (divisor == 0) {
        unsigned replyEax = value == 0 ? 0u : 0x7fffffffu + (value <= 0 ? 1u : 0u);
        unsigned replyEcx = replyEax;
        asm volatile("" : "+a"(replyEax), "+c"(replyEcx), "+d"(entryEdx)
                     : : "memory");
        return __builtin_bit_cast(int, replyEax);
    }
    const int quotient = 0x7fffffff / divisor;
    const long long product = static_cast<long long>(quotient) * value;
    unsigned replyEax = static_cast<unsigned>(product);
    unsigned replyEdx = static_cast<unsigned>(static_cast<unsigned long long>(product) >> 32);
    unsigned replyEcx = (__builtin_bit_cast(unsigned, divisor) & 0xffffff00u) | 0x10u;
    // 0x0045D949 changes CL only. Preserve the full divisor word across
    // the helper and double its low reply with the original DWORD SHL.
    asm volatile("call " NFS_ASM_CODE(8152736) "\n\t"
                 "shll $1, %%eax"
                 : "+a"(replyEax), "+d"(replyEdx), "+c"(replyEcx)
                 :
                 : "cc", "memory");
    asm volatile("" : "+a"(replyEax), "+d"(replyEdx), "+c"(replyEcx)
                 : : "memory");
    return __builtin_bit_cast(int, replyEax);
}

}  // namespace nfs::math

NFS_BIND_CODE(0x0045d920, nfs::math::Scale_45d920);
NFS_DIAGNOSTIC_CODE(0x0045d920, nfs::math::Scale_45d920);
