#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/math/sampling/tire_lateral_force_tuning.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/car/suspension/suspensionracer_tire.h"
#include "game/math/legacy/table.h"
#include "game/math/original_data/objects.h"
#include "game/math/sampling/sample_table.h"
#include "game/math/legacy/racer_tyre_response.h"

// SuspensionRacer_Tire_ComputeLateralForce, zPhysicsBehaviors.obj.
namespace nfs::math {

extern float tireLateralZeroDegreeSamples[6] __asm__("tire_lateral_zero_degree_samples");

namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *::nfs::OpaqueAt<T>(address);
}

inline float Constant(unsigned address) {
    return *::nfs::OpaqueAt<const float>(address);
}

inline long double Wide(float value) { return value; }

long double SampleLateralForceCurve(int degree, float position) {
    return RacerTyreLateralCurves()[degree].Sample(position);
}

}  // namespace

// 0x0068E090. Two curves at neighbouring whole indices, blended.
//
// 360 times a half is 180, so the second argument is a turn and the index is
// the whole degree of it. Past the sixth degree there is no pair to blend and
// one fixed curve answers alone. The only caller, the wheel step, supplies
// the absolute value of a signed binary angle scaled by 2^-16. The blended
// path therefore uses degrees 0 through 5 and their successors.
//
// The four scales that follow are the same in both arms: the whole-number
// field at +8 of the object at 0x008F8AA8, the object's own +0x128, the weight
// the object's table carries for its current slot, and 2500.
long double NFS_THISCALL SuspensionRacer_Tire_ComputeLateralForce(void* self, float along, float turn) {
    auto* const obj = static_cast<::nfs::car::SuspensionRacer_Tire*>(self);
    // The rounded copy is what the fraction is measured from; the truncation
    // to a whole index is taken from the register, before that rounding.
    const long double exact =
        Wide(turn) * Constant(NFS_AT_INT(sharedDegreesPerTurn)) * Constant(NFS_AT_INT(sharedGeneralHalf));
    const float degrees = static_cast<float>(exact);
    const int index = static_cast<int>(exact);

    const float place = static_cast<float>(Wide(along) * Constant(NFS_AT_INT(earlySharedFloat0p001)) *
                                           Constant(NFS_AT_INT(sharedFloat0p8)));

    void* const table = obj->field_100;
    const unsigned slot = obj->field_10c;
    const float weight =
        At<float>(At<void*>(table, 0x08), 0x18 + slot * 4u);

    long double answer;
    if (index >= 6) {
        // 0x0068E0FA: the count, then +0x128, then the weight -- another
        // order than the blend below, and the 80-bit rounding follows it.
        answer = SampleLateralForceCurve(6, place);
        answer *= static_cast<long double>(
            (*::nfs::Opaque(&TireLateralForceTuningSlot()))->multiplier);
        answer *= At<float>(self, 0x128);
        answer *= weight;
        answer *= Constant(NFS_AT_INT(rdata_008AB228));
        return answer;
    } else {
        const float first = static_cast<float>(SampleLateralForceCurve(index, place));
        const long double second = SampleLateralForceCurve(index + 1, place);

        const long double fraction = Wide(degrees) - static_cast<long double>(index);
        answer = (second - first) * fraction + first;
    }

    answer *= weight;
    answer *= static_cast<long double>((*::nfs::Opaque(&TireLateralForceTuningSlot()))->multiplier);
    answer *= At<float>(self, 0x128);
    answer *= Constant(NFS_AT_INT(rdata_008AB228));
    return answer;
}

}  // namespace nfs::math

NFS_BIND_CODE(0x0068e090, nfs::math::SuspensionRacer_Tire_ComputeLateralForce);
NFS_DIAGNOSTIC_CODE(0x0068e090, nfs::math::SuspensionRacer_Tire_ComputeLateralForce);
