#include "game/runtime/integer_shifts.h"
#include "core/hook.h"

namespace nfs::runtime {
// 0x007C8F30, __allshl. The count is read as `cl` only (`cmp cl,0x40`), the
// value arrives as edx:eax and the answer leaves the same way -- that is
// regparm(3) with a 64-bit return, not any of the named conventions.
//
// The three arms of the original (below 32, below 64, at or above 64) collapse
// into one shift: for a count in 32..63 the hardware answer, edx = low <<
// (count-32) and eax = 0, is bit for bit `value << count` taken in 64 bits.
unsigned long long NFS_REGPARM3 ShiftLeft64(unsigned low, unsigned high,
                                                   unsigned count) {
    const unsigned shift = count & 0xffu;
    const unsigned long long value =
        (static_cast<unsigned long long>(high) << 32) | low;
    if (shift >= 64u) {
        return 0;
    }
    return value << shift;
}

// 0x007C66A0, __allshr: the signed twin of the above. At or past 64 the
// original does not answer zero -- it fills both halves with the sign, which
// is what an arithmetic shift by 63 gives.
long long NFS_REGPARM3 ShiftRightSigned64(unsigned low, int high,
                                                 unsigned count) {
#if defined(__x86_64__)
    const unsigned shift = count & 0xffu;
    const auto bits = (static_cast<unsigned long long>(static_cast<unsigned>(high)) << 32) | low;
    return __builtin_bit_cast(long long, bits) >> (shift < 64 ? shift : 63);
#else
    // 0x007C66A0..0x007C66C0. CL is part of the observable reply:
    // only the 32..63 arm masks it, while the other arms retain the word.
    // Keep the original integer sequence and EDX:EAX without a new formula.
    unsigned answerLow = low;
    unsigned answerHigh = static_cast<unsigned>(high);
    asm volatile("cmpb $0x40, %%cl\n\t"
                 "jae 2f\n\t"
                 "cmpb $0x20, %%cl\n\t"
                 "jae 1f\n\t"
                 "shrdl %%cl, %%edx, %%eax\n\t"
                 "sarl %%cl, %%edx\n\t"
                 "jmp 3f\n\t"
                 "1: movl %%edx, %%eax\n\t"
                 "sarl $0x1f, %%edx\n\t"
                 "andb $0x1f, %%cl\n\t"
                 "sarl %%cl, %%eax\n\t"
                 "jmp 3f\n\t"
                 "2: sarl $0x1f, %%edx\n\t"
                 "movl %%edx, %%eax\n\t"
                 "3:"
                 : "+a"(answerLow), "+d"(answerHigh), "+c"(count)
                 :
                 : "cc");
    const unsigned long long answer =
        (static_cast<unsigned long long>(answerHigh) << 32) | answerLow;
    return __builtin_bit_cast(long long, answer);
#endif
}


}  // namespace nfs::runtime
NFS_BIND_CODE(0x007c8f30, nfs::runtime::ShiftLeft64);
NFS_DIAGNOSTIC_CODE(0x007c8f30, nfs::runtime::ShiftLeft64);
NFS_BIND_CODE(0x007c66a0, nfs::runtime::ShiftRightSigned64);
NFS_DIAGNOSTIC_CODE(0x007c66a0, nfs::runtime::ShiftRightSigned64);
