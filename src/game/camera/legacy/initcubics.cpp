#include "core/field.h"
#if defined(__x86_64__)
#include "game/camera/controllers/cubic_camera_numeric_runtime.h"
#endif
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void NFS_THISCALL PublishViewportMetrics(void* self, void* target);
}  // namespace nfs::math



// InitCubics, zCamera.obj.

namespace nfs::camera {
// 0x00468E40, 57 bytes. Starts the three cubics: field of view from the
// third argument (0x00468BE0, thiscall, `ret 0x4`), eye from the first and
// look from the second (0x00468C50, 0x00468D30, thiscall, `ret 0xC`), both
// with the fourth and fifth words. Thiscall, five stack words, `ret 0x14`.
using Fov468e40Fn = void NFS_THISCALL(void* self, void* receiver);
using Cubic468e40Fn = void NFS_THISCALL(void* self, void* receiver,
                                        const float* transform, void* owner);

void NFS_THISCALL InitCubics_468e40(void* self, void* eye, void* look,
                                    void* fov, const float* transform,
                                    void* owner) {
#if defined(__i386__)
    ::nfs::Named<Fov468e40Fn>(&::nfs::math::PublishViewportMetrics)(self, fov);
    ::nfs::CodeAt<Cubic468e40Fn>(0x00468c50u)(self, eye, transform, owner);
    ::nfs::CodeAt<Cubic468e40Fn>(0x00468d30u)(self, look, transform, owner);
#else
    auto* mover = static_cast<CameraMover*>(self);
    PublishCameraFovMotion(mover, static_cast<CameraMotionCurve*>(fov));
    SeedEyeCubic_468c50(self, static_cast<tCubic3D*>(eye), transform, static_cast<const float*>(owner));
    SeedLookCubic_468d30(self, static_cast<tCubic3D*>(look), transform, static_cast<const float*>(owner));
#endif
}

}  // namespace nfs::camera

NFS_BIND_CODE(0x00468E40, nfs::camera::InitCubics_468e40);
NFS_DIAGNOSTIC_CODE(0x00468E40, nfs::camera::InitCubics_468e40);
