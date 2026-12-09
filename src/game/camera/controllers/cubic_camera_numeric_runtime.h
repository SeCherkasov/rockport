#pragma once
#include "game/camera/controllers/cubiccameramover.h"
#include "game/camera/controllers/camera_motion_curves.h"
#include "game/camera/controllers/cameramover.h"

namespace nfs::camera {
// Borrowed external tuning records: five scalar keys and five X/Z pairs.
// The owner retains them throughout each numerical operation.
struct CubicCameraCurveTables {
    const float* acceleration;
    const float* rangeScale;
};
void SetCubicCameraCurveTables(CubicCameraCurveTables& tables);
#if defined(__i386__)
CubicCameraCurveTables OriginalCubicCameraCurveTables();
#endif
void NFS_THISCALL PublishCameraFovMotion(CameraMover*, CameraMotionCurve*);
void NFS_THISCALL InitCubics_468e40(void*, void*, void*, void*, const float*, void*);
}
namespace nfs::world { void NFS_THISCALL Sample_46f410(void*, float*, float); }
