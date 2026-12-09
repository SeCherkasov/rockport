#include "game/math/scalar/rounding.h"
#include "game/runtime/floating_point/double_classification.h"
#include "game/runtime/floating_integer.h"
#include "core/hook.h"
#include "game/runtime/original_data/objects.h"

namespace nfs::runtime {
bool FloatingInteger::IsIntegral(double value) {
    // Native 7CF693 narrows the rounded result before ordered comparison.
    volatile double rounded = math::RoundToCurrentMode(value);
    return value == rounded;
}

bool FloatingInteger::IsEven(double value) {
    // The first half is passed as F64. The comparison recomputes it wide;
    // it must not compare two copies of the narrowed outgoing argument.
    const long double half = static_cast<long double>(value) /
        copy::rdata_008BCB70.field_00;
    const long double roundedHalf = math::RoundToCurrentMode(
        static_cast<double>(half));
    return static_cast<long double>(value) /
        copy::rdata_008BCB70.field_00 == roundedHalf;
}

// 0x007CF660: cdecl double argument, full EAX answer, RET0.
int FloatingInteger::Classify(double value) {
    const unsigned classification =
        static_cast<unsigned>(DoubleClassification::Classify(value));
    if ((classification & 0x90u) != 0u || !IsIntegral(value)) {
        return 0;
    }
    return IsEven(value) ? 2 : 1;
}
}  // namespace nfs::runtime

NFS_BIND_CODE(0x007cf660, nfs::runtime::FloatingInteger::Classify);
NFS_DIAGNOSTIC_CODE(0x007cf660, nfs::runtime::FloatingInteger::Classify);
