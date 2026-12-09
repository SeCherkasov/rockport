#include "game/camera/controllers/camera_frame_state.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "game/camera/controllers/camera_track_kinds.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/preserve.h"
#include "core/original_data/shared/objects.h"

namespace nfs::camera {

alignas(16) constinit const CameraTrackDefaultWords cameraTrackDefaultWords = {
    0x01010000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x3f800000u,
    0x3f800000u, 0xc0966666u, 0x00000000u, 0x3fcccccdu, 0xc0966666u, 0x00000000u,
    0x3fcccccdu, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
    0x00000000u, 0x00000000u, 0x00000000u, 0x41c00000u, 0x41c00000u, 0x3f000000u,
    0x3f000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
    0x00000000u, 0x00002525u, 0x00006464u,
};

namespace {

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x0046D040. Thirty-three words of defaults copied over the object, and a
// global flag put down. The run is `rep movs`.
void NFS_THISCALL LoadDefaultBlock_46d040(void* self) {
    ::nfs::CopyWords(self, CameraTrackDefaults(), 0x21u);
    ::nfs::camera::CurrentCameraTrackDisplayState().directionFlip = 0u;
}

}  // namespace nfs::camera

NFS_BIND_CODE(0x0046d040, nfs::camera::LoadDefaultBlock_46d040);
NFS_DIAGNOSTIC_CODE(0x0046d040, nfs::camera::LoadDefaultBlock_46d040);
