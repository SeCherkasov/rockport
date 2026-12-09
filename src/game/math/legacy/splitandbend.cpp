#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
}  // namespace nfs::math



// SplitAndBend, zMisc.obj.

namespace nfs::math {
namespace {
inline float Constant(unsigned address) {
    return *::nfs::OpaqueAt<const float>(address);
}

inline long double Wide(float value) { return value; }

using SpreadFn = void NFS_THISCALL(void*, unsigned, float, float, float, float,
                                   float);

}  // namespace

// 0x00659E70. A number split into its floor and the four weights of the
// quadratic that goes with what is left over.
//
// The four are the halves of 4t - 3t^2 - 1, 9t^2 - 10t, 8t - 9t^2 + 1 and
// 3t^2 - 2t, in that order. Only the first term, 3t^2, goes through a float on
// the way -- the original stores it and reads it back twice; the ninefold one
// stays at full width on the register stack, and both are written here where
// the original puts them.
void NFS_THISCALL SplitAndBend_659e70(void* self, unsigned tag, float value) {
    const int truncated = static_cast<int>(value);
    float whole = static_cast<float>(truncated);
    if (static_cast<long double>(truncated) > value) {
        whole = static_cast<float>(Wide(whole) - Constant(NFS_AT_INT(sharedUnitAndBaseInterface)));
    }

    const long double part = Wide(value) - whole;
    const long double squared = part * part;
    const float thrice = static_cast<float>(Constant(NFS_AT_INT(sharedFloat3)) * squared);
    const long double ninefold = squared * Constant(NFS_AT_INT(earlySharedFloatNine));

    const float first = static_cast<float>(
        ((part * Constant(NFS_AT_INT(earlySharedFloatFour)) - thrice) - Constant(NFS_AT_INT(sharedUnitAndBaseInterface))) *
        Constant(NFS_AT_INT(sharedGeneralHalf)));
    const float second = static_cast<float>(
        (ninefold - part * Constant(NFS_AT_INT(earlySharedFloatTen))) * Constant(NFS_AT_INT(sharedGeneralHalf)));
    const float third = static_cast<float>(
        ((part * Constant(NFS_AT_INT(earlySharedFloatEight)) - ninefold) + Constant(NFS_AT_INT(sharedUnitAndBaseInterface))) *
        Constant(NFS_AT_INT(sharedGeneralHalf)));
    const float fourth = static_cast<float>((Wide(thrice) - (part + part)) *
                                            Constant(NFS_AT_INT(sharedGeneralHalf)));

    ::nfs::CodeAt<SpreadFn>(0x00659ce0u)(self, tag, whole, first, second, third,
                                         fourth);
}

}  // namespace nfs::math

NFS_BIND_CODE(0x00659e70, nfs::math::SplitAndBend_659e70);
NFS_DIAGNOSTIC_CODE(0x00659e70, nfs::math::SplitAndBend_659e70);
