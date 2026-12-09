#include "game/math/calculation.h"
#if defined(__i386__)
#include "core/original_data/shared/angular_and_sample_constants.h"
#endif
#include "game/math/transforms/transform.h"
#include "game/car/physics/inertia_tensor.h"
#if defined(__i386__)
#include "core/original_data/shared/objects.h"
#endif

namespace nfs::car {
namespace {
float Operand_geometryAndArticulation() {
#if defined(__i386__)
    return *reinterpret_cast<const volatile float*>(NFS_AT_INT(geometryAndArticulation));
#else
    return 0x1.0c6f7ap-20f;
#endif
}
float Operand_sharedUnitAndBaseInterface() {
#if defined(__i386__)
    return *reinterpret_cast<const volatile float*>(NFS_AT_INT(sharedUnitAndBaseInterface));
#else
    return 1.0f;
#endif
}
float Constant(unsigned address) {
    return *reinterpret_cast<const volatile float*>(address);
}
math::Calculation Invert(const volatile float& value) {
    return math::WithPrecision([&]<class Real>() -> math::Calculation {

    const float observed = value;
    if (observed > Operand_geometryAndArticulation()) {
        return static_cast<Real>(Operand_sharedUnitAndBaseInterface()) / value;
    }
    return value;

    });
}
}

void InertiaTensor::BuildWorldInverse(void* basis, float* output) const {
    BuildWorldInverseArguments(basis, output);
}

void InertiaTensor::BuildWorldInverseArguments(void* const& actualBasis,
                                              float* const& actualOutput) const {
    return math::WithPrecision([&]<class Real>() -> void {

    const auto& fields = static_cast<const volatile InertiaTensor&>(*this);
    const Real third = Invert(fields.z);
    const Real second = Invert(fields.y);
    const Real first = Invert(fields.x);
    float* const output = static_cast<float* const volatile&>(actualOutput);
    auto* const result = static_cast<volatile float*>(output);
    result[0] = first;
    void* const basis = static_cast<void* const volatile&>(actualBasis);
    result[5] = second;
    result[10] = third;
    result[15] = 1.0f;
    result[14] = 0.0f;
    result[13] = 0.0f;
    result[12] = 0.0f;
    result[11] = 0.0f;
    result[9] = 0.0f;
    result[8] = 0.0f;
    result[7] = 0.0f;
    result[6] = 0.0f;
    result[4] = 0.0f;
    result[3] = 0.0f;
    result[2] = 0.0f;
    result[1] = 0.0f;

    float transposed[16];
    float joined[16];
    static_cast<const math::Matrix4*>(basis)->TransposeTo(
        *reinterpret_cast<math::Matrix4*>(transposed));
    reinterpret_cast<const math::Matrix4*>(output)->Multiply(
        *static_cast<const math::Matrix4*>(basis),
        *reinterpret_cast<math::Matrix4*>(joined));
    reinterpret_cast<const math::Matrix4*>(transposed)->Multiply(
        *reinterpret_cast<const math::Matrix4*>(joined),
        *reinterpret_cast<math::Matrix4*>(output));

    });
}
}  // namespace nfs::car
