#include "core/hook.h"
#include "core/original.h"
#include "game/camera/controllers/cubiccameramover.h"

namespace nfs::camera {
void CubicCameraMover::SetDisableLag(unsigned char disable) {
    static_cast<volatile CubicCameraMover*>(this)->field_a0 = disable == 0 ? 1 : 0;
}
unsigned CubicCameraMover::LookbackAngle() const {
    return static_cast<const volatile CubicCameraMover*>(this)->field_a1 != 0 ? 0x8000u : 0u;
}
// Native 4741B0: ECX self, actual S4 byte, RET4.
void NFS_THISCALL SetDisableLag_4741b0(void* self, unsigned char disable) {
    static_cast<CubicCameraMover*>(self)->SetDisableLag(disable);
}
// Native 4741D0: ECX self, bare RET, EAX 0/8000.
unsigned NFS_THISCALL GetLookbackAngle_4741d0(void* self) {
    return static_cast<CubicCameraMover*>(self)->LookbackAngle();
}
}  // namespace nfs::camera

NFS_BIND_CODE(0x004741b0, nfs::camera::SetDisableLag_4741b0);
NFS_DIAGNOSTIC_CODE(0x004741b0, nfs::camera::SetDisableLag_4741b0);
NFS_BIND_CODE(0x004741d0, nfs::camera::GetLookbackAngle_4741d0);
NFS_DIAGNOSTIC_CODE(0x004741d0, nfs::camera::GetLookbackAngle_4741d0);
