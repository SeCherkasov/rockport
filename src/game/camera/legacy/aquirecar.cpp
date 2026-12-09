#include "game/camera/actions/cd_action_showcase.h"
#include "core/hook.h"
namespace nfs::camera {
void NFS_THISCALL ShowcaseAcquire_473ac0(void* self) {
    static_cast<CDActionShowcase*>(self)->AcquireCar();
}
}
NFS_BIND_CODE(0x00473ac0, nfs::camera::ShowcaseAcquire_473ac0);
NFS_DIAGNOSTIC_CODE(0x00473ac0, nfs::camera::ShowcaseAcquire_473ac0);
