#include "core/hook.h"
#include "core/original.h"
#include "game/camera/controllers/camera_track_kinds.h"
#include "game/camera/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// NameOfCode, zCamera.obj.

namespace nfs::camera {
// 0x0046EE90. Name by code over six twenty-four-byte records; the miss answers
// with the game's own "Uknown".
const char* NameOfCode_46ee90(unsigned code) {
    for (const auto& kind : CameraTrackKinds()) {
        if (kind.key == code) return static_cast<const char*>(kind.name);
    }
    return reinterpret_cast<const char*>(NFS_AT(rdata_00894B6C));
}

}  // namespace nfs::camera

NFS_BIND_CODE(0x0046ee90, nfs::camera::NameOfCode_46ee90);
NFS_DIAGNOSTIC_CODE(0x0046ee90, nfs::camera::NameOfCode_46ee90);
