#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/world/roads/nav_cookie.h"

#include "core/original.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/original_data/shared/objects.h"

namespace nfs::world {
namespace {
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
}

// 0x00764c20: unordered parameters take the zero branch before scaling.
void NavCookie::SetSegmentParameter(unsigned parameterWord) {
    const volatile unsigned captured = parameterWord;
    const float parameter = __builtin_bit_cast(float, captured);
    long double value;
    if (parameter > Global<const float>(NFS_AT(sharedFloatZero))) {
        value = parameter;
        if (Global<const float>(NFS_AT(sharedUnitAndBaseInterface)) < parameter) {
            value = Global<const float>(NFS_AT(sharedUnitAndBaseInterface));
        }
    } else {
        value = Global<const float>(NFS_AT(sharedFloatZero));
    }
    segmentParameter = static_cast<unsigned short>(
        math::IntegerConversion::ToInt32(value * Global<const float>(NFS_AT(sharedFloat65535))));
}

// Inlined in 0x00776600: replace the segment without touching direction.
void NavCookie::SetSegmentNumber(unsigned number) {
    const unsigned short word = segmentAndDirection;
    segmentAndDirection = static_cast<unsigned short>(word ^ ((word ^ number) & 0x7fffu));
}

void NavCookie::CopyDirectionFrom(const NavCookie& source) {
    const unsigned short word = segmentAndDirection;
    const unsigned short from = source.segmentAndDirection;
    segmentAndDirection = static_cast<unsigned short>(from ^ ((from ^ word) & 0x7fffu));
}

}  // namespace nfs::world
