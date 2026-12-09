#if defined(__x86_64__)
#include "game/camera/motion/camera_shake_rig.h"
#include "game/camera/motion/camera_shake_noise.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/math/scalar/sine.h"
#include "game/math/scalar/fixedangle.h"
#include "game/math/vectors/vector_transform.h"
#include "platform/render/math.h"
#include "core/hook.h"
#include <bit>
namespace nfs::camera {
namespace {
const volatile unsigned short* sharedAngularSpan;
template <class Real> math::Calculation R(math::Calculation value) {
    return math::RoundCalculation<Real>(value);
}
float F(math::Calculation value) { return math::StoreCalculation32(value); }
template <class Real> unsigned Angle(CameraShakeRig& rig, unsigned angle,const volatile unsigned short* reference) {
    const unsigned half = static_cast<unsigned short>(std::bit_cast<unsigned>(rig.angularSpan)) >> 1;
    const float scale = F(math::SineOfPackedAngle(static_cast<unsigned short>(half)));
    const float scaled = F(R<Real>(math::SineOfPackedAngle(static_cast<unsigned short>(angle)) * scale));
    const unsigned limit = reference ? *reference : *sharedAngularSpan;
    const auto denominator = math::SineOfPackedAngle(static_cast<unsigned short>(limit >> 1));
    const float ratio = F(R<Real>(math::Calculation(scaled) / denominator));
    return static_cast<unsigned>(math::ArcSine_45dd10(ratio));
}
template <class Real>
void* Apply(CameraShakeRig& rig, float* const volatile& actualMatrix, const volatile float& phase,
            const volatile float& spread,const volatile unsigned short* reference) {
    float first[4], second[4];
    for (unsigned i = 0; i < 4; ++i) {
        const float argument = F(R<Real>(math::Calculation(rig.first.rates[i]) * phase));
        first[i] = F(CameraShakeNoise::Fractal(argument));
    }
    for (unsigned i = 0; i < 4; ++i)
        first[i] = F(R<Real>(math::Calculation(first[i]) * rig.first.amplitudes[i]));
    for (unsigned i = 0; i < 4; ++i) {
        const float argument = F(R<Real>(math::Calculation(rig.second.rates[i]) * phase));
        second[i] = F(CameraShakeNoise::Fractal(argument));
    }
    auto secondX = R<Real>(math::Calculation(second[0]) * rig.second.amplitudes[0]);
    for (unsigned i = 1; i < 4; ++i)
        second[i] = F(R<Real>(math::Calculation(second[i]) * rig.second.amplitudes[i]));
    const auto x = R<Real>(secondX + first[0]);
    const float y = F(R<Real>(math::Calculation(second[1]) + first[1]));
    const float pitch = F(R<Real>(math::Calculation(second[2]) + first[2]));
    const float yaw = F(R<Real>(math::Calculation(second[3]) + first[3]));
    float matrix[16]{};
    matrix[0] = matrix[5] = matrix[10] = matrix[15] = 1;
    matrix[12] = F(R<Real>(x * spread));
    matrix[13] = F(R<Real>(math::Calculation(y) * spread));
    const float pitchDegrees = F(R<Real>(math::Calculation(pitch) * spread));
    const float yawDegrees = F(R<Real>(math::Calculation(yaw) * spread));
    const int pitchTurn = math::IntegerConversion::ToInt32(R<Real>(math::Calculation(pitchDegrees) * 65536));
    const unsigned firstAngle = Angle<Real>(rig, static_cast<unsigned>(pitchTurn / 360),reference);
    math::eRotateX(matrix, matrix, firstAngle);
    const int yawTurn = math::IntegerConversion::ToInt32(R<Real>(math::Calculation(yawDegrees) * 65536));
    const unsigned secondAngle = Angle<Real>(rig, static_cast<unsigned>(yawTurn / 360),reference);
    math::eRotateY(matrix, matrix, secondAngle);
    float* target = actualMatrix;
    return platform::render::MatrixMultiply(target, target, matrix);
}
} // namespace
void SetCameraShakeAngularLimit(const volatile unsigned short& limit) { sharedAngularSpan = &limit; }
void* CameraShakeRig::Apply(float* const volatile& matrix, const volatile float& phase,
                            const volatile float& spread) {
    return math::WithPrecision(
        [&]<class Real>() { return camera::Apply<Real>(*this,matrix,phase,spread,nullptr); });
}
void* CameraShakeRig::ApplyWithAngularLimit(float* const volatile& matrix,const volatile float& phase,
        const volatile float& spread,const volatile unsigned short& reference){
    return math::WithPrecision(
        [&]<class Real>() { return camera::Apply<Real>(*this,matrix,phase,spread,&reference); });
}
void* NFS_THISCALL ApplyCameraShakeRig(CameraShakeRig* self, void* matrix, float phase, float spread) {
    float* volatile destination = static_cast<float*>(matrix);
    return self->Apply(destination, phase, spread);
}
} // namespace nfs::camera
NFS_BIND_CODE(0x00467420, nfs::camera::ApplyCameraShakeRig);
NFS_DIAGNOSTIC_CODE(0x00467420, nfs::camera::ApplyCameraShakeRig);
#endif
