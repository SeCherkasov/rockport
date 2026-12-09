#include "core/hook.h"
#include "core/original.h"

// A rounded 16.16 fixed-point product. Belongs next to math/fixedmul.cpp.

namespace nfs::math {

// 0x007FAB0E, 19 bytes. The signed 64-bit product of the two words
// (`imul`), shifted right by 16 and rounded: `shr eax,0x10` leaves bit 15
// of the low word in CF, and `adc` adds it to (high << 16) + (low >> 16).
// Only eax is answered. It sits among the movie codecs (0x007F9173..
// 0x007FB0F9) with no caller left; placed by its content. Cdecl, bare
// `ret`.
int FixedMulRound_7fab0e(int left, int right) {
    const long long product = static_cast<long long>(left) * right;
    const unsigned low = static_cast<unsigned>(product);
    const unsigned high = static_cast<unsigned>(product >> 32);
    return static_cast<int>((high << 16) + (low >> 16) + ((low >> 15) & 1u));
}

}  // namespace nfs::math

NFS_BIND_CODE(0x007fab0e, nfs::math::FixedMulRound_7fab0e);
NFS_DIAGNOSTIC_CODE(0x007fab0e, nfs::math::FixedMulRound_7fab0e);
