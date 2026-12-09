#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// A 16.16 fixed-point product.

namespace nfs::math {

// 0x007C66A0, __allshr: the 64-bit value in edx:eax and the count in cl,
// which regparm(3) says as (low, high, count).
using Shift45c830Fn = long long NFS_REGPARM3(unsigned low, int high,
                                             int count);

// 0x0045C830, 15 bytes. The signed 64-bit product of the two words
// (`imul`), shifted right by 16 through __allshr, which the original reaches
// by a tail jump; the answer is the whole edx:eax. No caller in the image.
// Cdecl, two stack words, bare `ret`.
long long FixedMul_45c830(int left, int right) {
    const long long product = static_cast<long long>(left) * right;
#if defined(__x86_64__)
    return product >> 16;
#else
    return ::nfs::CodeAt<Shift45c830Fn>(0x007c66a0u)(
        static_cast<unsigned>(product), static_cast<int>(product >> 32), 16);
#endif
}

}  // namespace nfs::math

NFS_BIND_CODE(0x0045c830, nfs::math::FixedMul_45c830);
NFS_DIAGNOSTIC_CODE(0x0045c830, nfs::math::FixedMul_45c830);
