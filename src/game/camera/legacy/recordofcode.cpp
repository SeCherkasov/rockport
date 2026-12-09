#include "core/hook.h"
#include "game/camera/controllers/camera_track_kinds.h"

namespace nfs::camera {

// 0x0046EEC0. The record itself, where 0x0046EE90 next door answers with its
// name; the same six twenty-four-byte entries and the same key at +0x4.
const void* RecordOfCode_46eec0(unsigned code) {
    for (const auto& kind : CameraTrackKinds()) {
        if (kind.key == code) return &kind;
    }
    return nullptr;
}

}  // namespace nfs::camera

NFS_BIND_CODE(0x0046eec0, nfs::camera::RecordOfCode_46eec0);
NFS_DIAGNOSTIC_CODE(0x0046eec0, nfs::camera::RecordOfCode_46eec0);
