#include "game/math/calculation.h"
#if defined(__i386__)
#include "core/original_data/shared/shared_float_operands.h"
#endif
#include "game/car/physics/drag_force.h"
#include "game/math/legacy/rawmath.h"
#if defined(__i386__)
#include "core/original_data/shared/objects.h"
#endif

namespace nfs::car {
namespace {
using Word = unsigned __attribute__((may_alias));
float Rounded(math::Calculation value) {
    volatile float result = static_cast<float>(value);
    return result;
}
template<class T> T Capture(const T& value) {
    return static_cast<const volatile T&>(value);
}
}

void DragForce::Calculate(const float* velocity, const float* coefficients,
                          const float* projectedArea, float density) {
    CalculateArguments(velocity, coefficients, projectedArea, density);
}

// 0x00696250 retains the root in x87 precision through all vector writes.
// Its first argument cell is scratch for squared speed after pointer capture.
void DragForce::CalculateArguments(const float*& actualVelocity,
    const float* const& actualCoefficients, const float* const& actualArea,
    const float& actualDensity) {
    return math::WithPrecision([&]<class Real>() -> void {

    auto& force = static_cast<volatile DragForce&>(*this);
    force.x = 0.0f;
    force.y = 0.0f;
    force.z = 0.0f;
    const volatile float* const velocity = Capture(actualVelocity);
    const Real vz = velocity[2];
    const Real vy = velocity[1];
    const Real vx = velocity[0];
    auto& square = *reinterpret_cast<volatile Word*>(&actualVelocity);
    square = __builtin_bit_cast(Word, Rounded((vx * vx + vy * vy) + vz * vz));
    const Real speed = Named<math::SquareRootRawFn>(&math::SquareRootRaw)(
        __builtin_bit_cast(float, static_cast<Word>(square)));

    const Real freshX = velocity[0];
    const volatile float* const area = Capture(actualArea);
    force.x = Rounded(freshX * area[0]);
    const Real areaY = area[1];
    force.y = Rounded(areaY * velocity[1]);
    const Real areaZ = area[2];
    const volatile float* const coefficients = Capture(actualCoefficients);
    force.z = Rounded(areaZ * velocity[2]);
    force.x = Rounded(static_cast<Real>(coefficients[0]) * force.x);
    force.y = Rounded(static_cast<Real>(coefficients[1]) * force.y);
    force.z = Rounded(static_cast<Real>(coefficients[2]) * force.z);

    const Real withDensity = speed * Capture(actualDensity);
    const float half =
#if defined(__i386__)
        *reinterpret_cast<const volatile float*>(NFS_AT(sharedFloatNegativeHalf));
#else
        -0.5f;
#endif
    const Real factor = withDensity * half;
    force.x = Rounded(factor * force.x);
    force.y = Rounded(factor * force.y);
    force.z = Rounded(factor * force.z);

    });
}
}  // namespace nfs::car
