#include "game/camera/actions/camera_action_deletion_entries.h"
#include "game/camera/actions/cd_action_showcase.h"
#include "game/camera/actions/cd_action_ice.h"
#include "game/memory/legacy/memory.h"
#include "core/hook.h"

namespace nfs::camera {

// Existing native destruction boundaries; their policies remain unchanged.
void NFS_THISCALL Destroy_473860(void* self);
void NFS_THISCALL Destroy_473cd0(void* self);

// 0x0047A820. The flags word is captured by value before destruction.
void* NFS_THISCALL CDActionShowcase::Delete(void* self, unsigned flags) {
    Destroy_473860(self);
    if ((flags & 1u) != 0 && self != nullptr) {
        ::nfs::memory::FastMemFree(
            ::nfs::memory::kFastMem, self, 0x48u, nullptr);
    }
    return self;
}

// 0x0047A850. The flags word is captured by value before destruction.
void* NFS_THISCALL CDActionIce::Delete(void* self, unsigned flags) {
    Destroy_473cd0(self);
    if ((flags & 1u) != 0 && self != nullptr) {
        ::nfs::memory::FastMemFree(
            ::nfs::memory::kFastMem, self, 0x2f0u, nullptr);
    }
    return self;
}

}  // namespace nfs::camera

NFS_BIND_CODE(0x0047a820, nfs::camera::CDActionShowcase::Delete);
NFS_DIAGNOSTIC_CODE(0x0047a820, nfs::camera::CDActionShowcase::Delete);

NFS_BIND_CODE(0x0047a850, nfs::camera::CDActionIce::Delete);
NFS_DIAGNOSTIC_CODE(0x0047a850, nfs::camera::CDActionIce::Delete);

NFS_BIND_CODE(0x00473a30, nfs::camera::DeleteCameraActionFromInterface<0x18u, &nfs::camera::CDActionShowcase::Delete>);
NFS_DIAGNOSTIC_CODE(0x00473a30, nfs::camera::DeleteCameraActionFromInterface<0x18u, &nfs::camera::CDActionShowcase::Delete>);
NFS_BIND_CODE(0x00473f40, nfs::camera::DeleteCameraActionFromInterface<0x18u, &nfs::camera::CDActionIce::Delete>);
NFS_DIAGNOSTIC_CODE(0x00473f40, nfs::camera::DeleteCameraActionFromInterface<0x18u, &nfs::camera::CDActionIce::Delete>);
