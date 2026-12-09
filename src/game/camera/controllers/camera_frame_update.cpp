#include "game/camera/controllers/camera_frame_update.h"
#include "game/camera/motion/camera_shaker_playback.h"
#include "core/hook.h"

namespace nfs::camera {

unsigned CameraFrameUpdater::UpdateAll(unsigned tickWord) {
    // 480C11 captures the raw word once, before any binding callback runs.
    // A plain by-value formal can be reloaded from its borrowed caller cell.
    const volatile unsigned capturedTickWord = tickWord;
    const unsigned bindingsReply = UpdateBindings(capturedTickWord);
    return CameraShakerPlayback::Advance(capturedTickWord, bindingsReply);
}

} // namespace nfs::camera

NFS_BIND_CODE(0x00480c10, nfs::camera::CameraFrameUpdater::UpdateAll);
NFS_DIAGNOSTIC_CODE(0x00480c10, nfs::camera::CameraFrameUpdater::UpdateAll);
