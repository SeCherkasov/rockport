#include "game/math/calculation.h"
#include "game/car/physics/contact_limits.h"
#include "game/math/legacy/rawmath.h"
#if defined(__i386__)
#include "core/original_data/shared/objects.h"
#endif

namespace nfs::car {
namespace {
using Word = unsigned __attribute__((may_alias));
float Round(math::Calculation value) {
    volatile float rounded = static_cast<float>(value);
    return rounded;
}
template<class T> T Capture(const T& value) {
    return static_cast<const volatile T&>(value);
}
float Zero() {
#if defined(__i386__)
    return *reinterpret_cast<const volatile float*>(NFS_AT(sharedFloatZero));
#else
    return 0.0f;
#endif
}
}

int ContactLimits::Project(const float* velocity, float distance,
                           const float* normal, float* output) const {
    return ProjectArguments(velocity, distance, normal, output);
}

// 0x004886F0 reuses its distance and output argument cells as F32 scratch.
int ContactLimits::ProjectArguments(const float* const& actualVelocity,
    float& actualDistance, const float* const& actualNormal, float*& actualOutput) const {
    return math::WithPrecision([&]<class Real>() -> int {

    const Real reverse = -static_cast<Real>(Capture(actualDistance));
    float* const capturedOutput = Capture(actualOutput);
    volatile float* const output = capturedOutput;
    actualDistance = Round(reverse);
    const float initialDistance = Capture(actualDistance);
    output[2] = 0.0f;
    const float zero = Zero();
    output[1] = 0.0f;
    output[0] = 0.0f;
    if (initialDistance <= zero) return 0;

    const volatile float* const normal = Capture(actualNormal);
    const Real xProduct = static_cast<Real>(Capture(actualDistance)) * normal[0];
    const float yProduct = Round(static_cast<Real>(Capture(actualDistance)) * normal[1]);
    const Real zWideProduct = static_cast<Real>(Capture(actualDistance)) * normal[2];
    const volatile float* const velocity = Capture(actualVelocity);
    const float zProduct = Round(zWideProduct);
    const Real x = xProduct + velocity[0];
    const Real y = static_cast<Real>(yProduct) + velocity[1];
    const float z = Round(static_cast<Real>(zProduct) + velocity[2]);
    const float roundedX = Round(x);
    output[0] = roundedX;
    output[1] = Round(y);
    output[2] = z;

    const Real outZ = output[2];
    const Real outY = output[1];
    const Real outX = output[0];
    auto& lengthCell = *reinterpret_cast<volatile Word*>(&actualOutput);
    lengthCell = __builtin_bit_cast(Word, Round((outX * outX + outY * outY) + outZ * outZ));
    const Real length = Named<math::SquareRootRawFn>(&math::SquareRootRaw)(
        __builtin_bit_cast(float, static_cast<Word>(lengthCell)));
    lengthCell = __builtin_bit_cast(Word, Round(length));
    if (length <= Zero()) return 1;

    const auto& limits = static_cast<const volatile ContactLimits&>(*this);
    if (!(static_cast<Real>(Capture(actualDistance)) * limits.saturationScale <
          __builtin_bit_cast(float, static_cast<Word>(lengthCell)))) {
        output[0] = Round(-static_cast<Real>(output[0]));
        output[1] = Round(-static_cast<Real>(output[1]));
        output[2] = Round(-static_cast<Real>(output[2]));
        return 1;
    }
    const Real scale = -(static_cast<Real>(Capture(actualDistance)) * limits.responseScale /
        __builtin_bit_cast(float, static_cast<Word>(lengthCell)));
    output[0] = Round(scale * output[0]);
    output[1] = Round(scale * output[1]);
    output[2] = Round(scale * output[2]);
    return 2;

    });
}
}  // namespace nfs::car
