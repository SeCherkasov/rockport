#include "game/car/suspension/suspension_wheel.h"
#include "game/math/calculation.h"
#include "game/math/scalar/tableangle.h"
#if defined(__i386__)
#include "core/original_data/shared/objects.h"
#endif
#include <bit>

namespace nfs::car {
namespace {
float RoundContact(math::Calculation value) {
    volatile float result = static_cast<float>(value);
    return result;
}
float ContactZero() {
#if defined(__i386__)
    return *reinterpret_cast<const volatile float*>(NFS_AT(sharedFloatZero));
#else
    return 0.0f;
#endif
}
}
void SuspensionWheel::ConfigureContact(WheelConfigureArguments& arguments) {
    math::WithPrecision([&]<class Real>() {
        // The sign belongs to the initial rolling input. The raw input captures
        // precede the stores, while magnitude and angle inputs follow them.
        const float initialRolling = arguments.rolling.value;
        const bool negative = initialRolling < ContactZero();
        const unsigned loadBits = arguments.loadOrMagnitude.bits;
        const unsigned sidewaysBits = arguments.sideways.bits;
        const unsigned rollingBits = arguments.rolling.bits;
        load.bits = loadBits;
        previousRolling.bits = rollingBits;
        previousLateral.bits = sidewaysBits;

        if (negative) {
            const Real rolling = arguments.rolling.value;
            arguments.loadOrMagnitude.value = RoundContact(-rolling);
        } else {
            // Preserve the raw unordered/nonnegative word, including signed zero.
            arguments.loadOrMagnitude.bits = arguments.rolling.bits;
        }
        const unsigned magnitude = arguments.loadOrMagnitude.bits;
        const unsigned sideways = arguments.sideways.bits;
        slipAngle.value = RoundContact(::nfs::math::TableAngleScrubbed(
            std::bit_cast<float>(sideways), std::bit_cast<float>(magnitude)));
        UpdateRollingResponse(arguments);
    });
}
void SuspensionWheel::UpdateRollingResponse(WheelConfigureArguments& arguments) {
    math::WithPrecision([&]<class Real>() {
        // Angle lookup may mutate wheel storage or any borrowed incoming word.
        if (locked != 0) {
            angularVelocity.bits = 0u;
        } else {
            const Real rolling = arguments.rolling.value;
            const float offset = rollingOffset.value;
            const Real shifted = rolling + offset;
            const float wheelRadius = radius.value;
            angularVelocity.value = RoundContact(shifted / wheelRadius);
        }
        // D0's publication may alias the original rolling formal: read it again.
        const Real wheelRadius = radius.value;
        const float angular = angularVelocity.value;
        const Real surface = wheelRadius * angular;
        const float rolling = arguments.rolling.value;
        rollingResidual.value = RoundContact(surface - rolling);
    });
}
#if defined(__x86_64__)
void SuspensionWheel::ConfigureContactEntry(void* self, float sideways,
                                            float rolling, float load,
                                            unsigned step) {
    WheelConfigureArguments arguments{{sideways}, {rolling}, {load}, step};
    static_cast<SuspensionWheel*>(self)->ConfigureContact(arguments);
}
#endif
} // namespace nfs::car
