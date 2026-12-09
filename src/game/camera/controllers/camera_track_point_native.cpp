#if defined(__x86_64__)
#include "game/camera/controllers/camera_track_point.h"
#include "core/hook.h"
#include "game/camera/controllers/camera_collision.h"
#include "game/math/precision_arithmetic.h"
namespace nfs::math { void* eMulVector3(void*, const void*, const void*); }
namespace nfs::camera {
namespace { CameraTrackPointEnvironment* environment; }
void SetCameraTrackPointEnvironment(CameraTrackPointEnvironment& value) { environment = &value; }
CameraTrackPointEnvironment& CurrentCameraTrackPointEnvironment() { return *environment; }
void AdjustCameraTrackPoint(CameraTrackPointEnvironment& state, float* const volatile& pointCell) {
    const void* const world = state.services.CinematicWorld();
    if (!world) return;
    const void* const view = state.services.View(world);
    if (!view || !state.services.Ready(view)) return;
    float transformed[4]{};
    const float* const matrix = state.services.Matrix(view);
    float* const point = pointCell;
    math::eMulVector3(transformed, matrix, point);
    const int held = state.heightHoldCount;
    if (held <= 0) {
        const float* const again = state.services.Matrix(view);
        state.referenceHeight = static_cast<float>(CameraGroundHeight(state.scene, state.flowState, again + 12));
    }
    const auto height = CameraHeightAboveReference(state.scene, state.flowState, state.referenceHeight, transformed);
    math::WithPrecision([&]<class Real>() {
        auto* output = static_cast<volatile float*>(point);
        output[2] = static_cast<float>(math::RoundCalculation<Real>(height + math::Calculation(output[2])));
    });
}
void NFS_THISCALL SampleView_47b300(void*,float* point){
    float* volatile borrowed=point;
    AdjustCameraTrackPoint(CurrentCameraTrackPointEnvironment(),borrowed);
}
} // namespace nfs::camera
NFS_BIND_CODE(0x0047b300,nfs::camera::SampleView_47b300);
NFS_DIAGNOSTIC_CODE(0x0047b300,nfs::camera::SampleView_47b300);
#endif
