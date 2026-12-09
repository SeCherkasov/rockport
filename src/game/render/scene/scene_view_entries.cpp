#include "game/render/scene/scene_view.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::render {

int NFS_THISCALL PixelSize_4fcac0(void* self, const float* centre, float radius) {
    return static_cast<SceneView*>(self)->ProjectedSphereSize(centre, radius);
}

void NFS_THISCALL AttachMover_502980(void* self, void* mover) {
    static_cast<SceneView*>(self)->AttachCameraMover(mover);
}

unsigned NFS_THISCALL Unattach_5029b0(void* self, void* mover) {
    return static_cast<SceneView*>(self)->DetachCameraMover(mover);
}

void* NFS_THISCALL Construct_505f80(void* self) {
    static_cast<SceneView*>(self)->Initialize();
    return self;
}

}  // namespace nfs::render

NFS_BIND_CODE(0x004fcac0, nfs::render::PixelSize_4fcac0);
NFS_DIAGNOSTIC_CODE(0x004fcac0, nfs::render::PixelSize_4fcac0);
NFS_BIND_CODE(0x00502980, nfs::render::AttachMover_502980);
NFS_DIAGNOSTIC_CODE(0x00502980, nfs::render::AttachMover_502980);
NFS_BIND_CODE(0x005029b0, nfs::render::Unattach_5029b0);
NFS_DIAGNOSTIC_CODE(0x005029b0, nfs::render::Unattach_5029b0);
NFS_BIND_CODE(0x00505f80, nfs::render::Construct_505f80);
NFS_DIAGNOSTIC_CODE(0x00505f80, nfs::render::Construct_505f80);
