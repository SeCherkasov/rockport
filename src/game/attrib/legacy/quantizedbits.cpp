#include "game/math/scalar/integer_conversion.h"
#include "game/containers/packed_bit_fields.h"
#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
}  // namespace nfs::attrib



// A float in [0, 1] packed into a bit run, next to attrib/bitfields.cpp:
// the run itself is written by PackedBitFields::WriteRun (0x005C5D40), which
// the bit-field packers of attrib/bitfields.cpp reach as well.

namespace nfs::attrib {
namespace {


}  // namespace

// 0x005C5E00, 50 bytes. `fraction` scaled to the largest value `width` bits
// hold and truncated toward zero by _ftol, then written as a run of `width`
// bits at bit `bit` of `base` through 0x005C5D40. The scale is
// `(1 << width) - 1` by `shl eax,cl` (the count masked to five bits), loaded
// with a signed `fild` over the width slot and multiplied by the float at
// full width (0x005C5E1B..0x005C5E1F), no rounding in between. The width
// passed on is the caller's, pushed before its slot is reused. Nothing in the
// image calls it. cdecl, four stack words, bare `ret`.
void WriteQuantized_5c5e00(float fraction, unsigned base, unsigned bit,
                           unsigned width) {
    const int scale = static_cast<int>((1u << (width & 0x1fu)) - 1u);
    const long double scaled =
        static_cast<long double>(scale) * static_cast<long double>(fraction);
    ::nfs::containers::PackedBitFields::WriteRun(
        static_cast<unsigned>(::nfs::math::IntegerConversion::ToInt32(scaled)),
        base, bit, width);
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x005c5e00, nfs::attrib::WriteQuantized_5c5e00);
NFS_DIAGNOSTIC_CODE(0x005c5e00, nfs::attrib::WriteQuantized_5c5e00);
