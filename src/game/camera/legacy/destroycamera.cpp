#include "game/camera/actions/cd_action_ice.h"
#include "core/hook.h"

namespace nfs::camera {
void NFS_THISCALL Destroy_473cd0(void* self) { static_cast<CDActionIce*>(self)->Destroy(); }
}
NFS_BIND_CODE(0x00473cd0, nfs::camera::Destroy_473cd0);
NFS_DIAGNOSTIC_CODE(0x00473cd0, nfs::camera::Destroy_473cd0);
