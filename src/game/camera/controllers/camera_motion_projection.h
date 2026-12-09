#pragma once
#include "game/camera/controllers/cameramover.h"
#include "game/camera/controllers/camera_motion_curves.h"

namespace nfs::camera {

// Three original incoming cells. Basis is captured after extrapolation;
// reference is read after the current-value publication has completed.
struct __attribute__((may_alias)) CameraProjectionArguments {
    CameraMotionCurves3* volatile sink;
    const void* volatile basis;
    const float* volatile reference;
};
#if defined(__i386__)
static_assert(sizeof(CameraProjectionArguments) == 12);
#endif

// Projects one of the mover's two motion channels into a destination basis.
// Scratch belongs to the operation, while the mover and its target stay live.
class CameraMotionProjection {
public:
    enum class Channel { Eye, Look };
    CameraMotionProjection(CameraMover& owner, CameraProjectionArguments& incoming)
        : owner_(owner), incoming_(incoming) {}
    void Publish(Channel channel);

private:
    void Extrapolate(unsigned position, unsigned direction);
    void PublishPosition();
    void ScaleDirection(unsigned direction);
    void PublishSlope();

    CameraMover& owner_;
    CameraProjectionArguments& incoming_;
    const void* basis_;
    CameraMotionCurves3* sink_;
    alignas(16) float extrapolated_[4];
    alignas(16) float slope_[4];
};

#if defined(__i386__)
__attribute__((naked, noipa))
#endif
void NFS_THISCALL ProjectCameraEyeMotion(CameraMover*, CameraMotionCurves3*,
                                        const void*, const float*);
#if defined(__i386__)
__attribute__((naked, noipa))
#endif
void NFS_THISCALL ProjectCameraLookMotion(CameraMover*, CameraMotionCurves3*,
                                         const void*, const float*);
}  // namespace nfs::camera
