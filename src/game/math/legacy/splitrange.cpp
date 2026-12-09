#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Split, zPhysics.obj.

namespace nfs::car {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}


}  // namespace

// 0x00668950, 80 bytes. Maps value from [low, high] onto count steps:
// x = (value - low) * (1 / (high - low)) * count (count widened unsigned,
// +2^32 from [0x00891214] when negative), truncated by _ftol; the
// fraction x - whole (whole widened the same way) is rounded into out and
// the whole part is left in eax. cdecl, `ret`.
unsigned Split_668950(unsigned count, float value, float low, float high,
                      float* fraction) {
    const long double inverse =
        NFS_OBJ(sharedUnitAndBaseInterface, .unity) /
        (static_cast<long double>(high) - low);
    const long double t = (static_cast<long double>(value) - low) * inverse;
    long double steps = static_cast<int>(count);
    if (static_cast<int>(count) < 0) {
        steps += NFS_OBJ(sharedUnsigned32WrapFloat);
    }
    const long double x = t * steps;
    const int whole = ::nfs::math::IntegerConversion::ToInt32(x);
    long double back = whole;
    if (whole < 0) {
        back += NFS_OBJ(sharedUnsigned32WrapFloat);
    }
    *fraction = static_cast<float>(x - back);
    return static_cast<unsigned>(whole);
}

}  // namespace nfs::car

NFS_BIND_CODE(0x00668950, nfs::car::Split_668950);
NFS_DIAGNOSTIC_CODE(0x00668950, nfs::car::Split_668950);
