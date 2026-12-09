#if defined(__x86_64__)
#include "game/camera/motion/camera_shake_rig.h"
#include "game/math/precision_arithmetic.h"
#include "core/hook.h"
#include <bit>
namespace nfs::camera {
namespace {
CameraShakeClocks* clocks;
constexpr float rates[4]{.213f, .175f, .153f, .192f};
constexpr float amplitudes[4]{.01f, .01f, .03f, .03f};
} // namespace
void SetCameraShakeClocks(CameraShakeClocks& value) { clocks = &value; }
void CameraShakeController::PublishDefaultRates() {
    CameraShakeRig* const selected = rig;
    for (unsigned i = 0; i < 4; ++i)
        selected->first.rates[i] = rates[i];
}
void CameraShakeController::PublishScaledAmplitudes(float scale) {
    CameraShakeRig* const selected = rig;
    math::WithPrecision([&]<class Real>() {
        for (unsigned i = 0; i < 4; ++i)
            selected->first.amplitudes[i] = math::StoreCalculation32(
                math::RoundCalculation<Real>(math::Calculation(amplitudes[i]) * scale));
    });
}
void NFS_THISCALL CameraShakeController::SubmitScaled(CameraShakeController* self, void* matrix, float scale,
                                                      unsigned char clock) {
    if (!(scale > 0))
        return;
    self->PublishDefaultRates();
    self->PublishScaledAmplitudes(scale);
    const unsigned counted = clock ? clocks->world : clocks->wall;
    const float phase = math::WithPrecision([&]<class Real>() {
        return math::StoreCalculation32(
            math::IntegerFloatProduct<Real>(std::bit_cast<int>(counted), .00025f));
    });
    ApplyCameraShakeRig(self->rig, matrix, phase, 1);
}
} // namespace nfs::camera
NFS_BIND_CODE(0x00468870, nfs::camera::CameraShakeController::SubmitScaled);
NFS_DIAGNOSTIC_CODE(0x00468870, nfs::camera::CameraShakeController::SubmitScaled);
#endif
