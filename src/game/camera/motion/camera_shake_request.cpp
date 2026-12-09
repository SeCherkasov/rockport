#if defined(__i386__)
#include "game/time/published_clock_ticks.h"
#include "game/camera/motion/camera_shake_rig.h"

#include "core/field.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::camera {
namespace {

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

// Native 46888D..4688DB: translation X/Y, then two angular channels.
constexpr float kDefaultRates[] = {0.213f, 0.175f, 0.153f, 0.192f};
// Equal coefficients still take four separate x87 products and rounded stores.
constinit const volatile float kDefaultAmplitudes[] = {0.01f, 0.01f, 0.03f, 0.03f};

// 468870 samples a plain pointer word separately for each publication.
CameraShakeRig* LoadRig(const CameraShakeController* controller) {
    CameraShakeRig* rig;
    __builtin_memcpy(&rig,
                     reinterpret_cast<const unsigned char*>(controller) + 0x1c,
                     sizeof rig);
    return rig;
}

}  // namespace

void CameraShakeController::PublishDefaultRates() {
    unsigned char* const plain = reinterpret_cast<unsigned char*>(LoadRig(this)) + 0x70;
    for (unsigned channel = 0; channel < 4; ++channel)
        ::nfs::StoreWord(plain, channel * sizeof(float), kDefaultRates[channel]);
}

void CameraShakeController::PublishScaledAmplitudes(float scale) {
    unsigned char* const scaled = reinterpret_cast<unsigned char*>(LoadRig(this)) + 0x80;
    for (unsigned channel = 0; channel < 4; ++channel) {
        const auto product = static_cast<long double>(kDefaultAmplitudes[channel]) * scale;
        ::nfs::StoreWord(scaled, channel * sizeof(float), static_cast<float>(product));
    }
}

// 468870: publish rates/amplitudes only for a positive scale, then submit the
// selected clock share. Each product keeps its original float store.
void NFS_THISCALL CameraShakeController::SubmitScaled(
    CameraShakeController* self, void* matrix, float scale, unsigned char clock) {
    if (!(scale > Constant(NFS_AT_INT(sharedFloatZero)))) {
        return;
    }

    self->PublishDefaultRates();
    self->PublishScaledAmplitudes(scale);

    const int counted = clock != 0 ? *reinterpret_cast<const int*>(NFS_AT_INT(publishedWorldClockTicks))
                                   : *reinterpret_cast<const int*>(NFS_AT_INT(publishedWallClockTicks));
    const float share = static_cast<float>(
        static_cast<long double>(counted) * Constant(NFS_AT_INT(sharedQuarterMillisecond)));

    ApplyCameraShakeRig(LoadRig(self), matrix, share, 1.0f);
}

}  // namespace nfs::camera

NFS_BIND_CODE(0x00468870, nfs::camera::CameraShakeController::SubmitScaled);
NFS_DIAGNOSTIC_CODE(0x00468870, nfs::camera::CameraShakeController::SubmitScaled);
#endif
