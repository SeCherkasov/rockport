#include "game/math/calculation.h"
#include "game/math/transforms/transform.h"
#include "game/car/physics/collision_frame_dynamics.h"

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
void StoreWord(float* output, unsigned index, float value) {
    reinterpret_cast<volatile Word*>(output)[index] = __builtin_bit_cast(Word, value);
}
}

void CollisionFrameDynamics::ContactArm(const float* point, float* output) {
    ContactArmArguments(point, output);
}

// 0x00486E30: only the translated X remains wide before subtraction.
void CollisionFrameDynamics::ContactArmArguments(const float* const& actualPoint,
                                                float* const& actualOutput) {
    return math::WithPrecision([&]<class Real>() -> void {

    auto& frame = static_cast<volatile CollisionFrame&>(frame_);
    float carried[3];
    reinterpret_cast<const math::Matrix4*>(frame_.basis)->Rotate(
        frame_.localCenter, carried);
    const Real x = static_cast<Real>(carried[0]) + frame.worldOrigin[0];
    const volatile float* const point = Capture(actualPoint);
    const float y = Round(static_cast<Real>(carried[1]) + frame.worldOrigin[1]);
    const float z = Round(static_cast<Real>(carried[2]) + frame.worldOrigin[2]);
    const Real dx = static_cast<Real>(point[0]) - x;
    const Real dy = static_cast<Real>(point[1]) - y;
    const Real dz = static_cast<Real>(point[2]) - z;
    float* const output = Capture(actualOutput);
    const float resultZ = Round(dz);
    const float resultX = Round(dx);
    StoreWord(output, 0, resultX);
    const float resultY = Round(dy);
    StoreWord(output, 1, resultY);
    StoreWord(output, 2, resultZ);

    });
}

void CollisionFrameDynamics::ApplyImpulse(const float* impulse, const float* arm,
                                          const void* tensor, float* linear,
                                          float* angular) {
    ApplyImpulseArguments(impulse, arm, tensor, linear, angular);
}

// 0x00486DA0: linear writes precede the cross-product reads, so aliases matter.
void CollisionFrameDynamics::ApplyImpulseArguments(const float* const& actualImpulse,
    const float* const& actualArm, const void* const& actualTensor,
    float* const& actualLinear, float* const& actualAngular) {
    return math::WithPrecision([&]<class Real>() -> void {

    const Real scale = static_cast<volatile CollisionFrame&>(frame_).inverseMass;
    const volatile float* const impulse = Capture(actualImpulse);
    volatile float* const linear = Capture(actualLinear);
    linear[0] = Round(scale * impulse[0]);
    linear[1] = Round(scale * impulse[1]);
    linear[2] = Round(scale * impulse[2]);
    const volatile float* const arm = Capture(actualArm);
    const float x = Round(static_cast<Real>(arm[1]) * impulse[2] - static_cast<Real>(impulse[1]) * arm[2]);
    const float y = Round(static_cast<Real>(impulse[0]) * arm[2] - static_cast<Real>(arm[0]) * impulse[2]);
    const Real zLeft = static_cast<Real>(impulse[1]) * arm[0];
    const Real zRight = static_cast<Real>(arm[1]) * impulse[0];
    float* const angular = Capture(actualAngular);
    StoreWord(angular, 0, x);
    StoreWord(angular, 1, y);
    StoreWord(angular, 2, Round(zLeft - zRight));
    const void* const tensor = Capture(actualTensor);
    static_cast<const math::Matrix4*>(tensor)->Rotate(angular, angular);

    });
}
}  // namespace nfs::car
