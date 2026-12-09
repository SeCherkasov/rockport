#include "core/field.h"
#if defined(__i386__)
#include "core/hook.h"
#endif
#include "core/opaque.h"
#include "core/original.h"
#include <bit>

// PositiveRemainder, zBWare.obj.

namespace nfs::math {
// 0x0045DB00. The modulus is taken by its magnitude and the remainder is walked
// up by it once when the value is negative. A negative exact multiple returns
// the span, rather than zero. NEG and the final products/subtractions wrap at
// 32 bits, including INT_MIN as modulus; IDIV still uses the signed span.
int PositiveRemainder_45db00(int value, int modulus) {
    unsigned spanBits = static_cast<unsigned>(modulus);
    if (modulus < 0) spanBits = 0u - spanBits;
    const int span = std::bit_cast<int>(spanBits);
    unsigned product = static_cast<unsigned>(value / span) * spanBits;
    if (value < 0) {
        product -= spanBits;
    }
    return std::bit_cast<int>(static_cast<unsigned>(value) - product);
}

}  // namespace nfs::math

#if defined(__i386__)
NFS_BIND_CODE(0x0045db00, nfs::math::PositiveRemainder_45db00);
NFS_DIAGNOSTIC_CODE(0x0045db00, nfs::math::PositiveRemainder_45db00);

#endif
