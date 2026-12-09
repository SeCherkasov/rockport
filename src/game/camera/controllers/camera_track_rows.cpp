#include "game/camera/controllers/camera_track_rows.h"
#include "game/camera/controllers/camera_cut_track.h"
#include "game/camera/controllers/camera_track_node.h"
#include "core/hook.h"
#include <cstdint>

namespace nfs::camera {
CameraTrackNode* CameraTrackRows::StepFrom(const CameraTrackNode* row, unsigned forward) const {
    if (track_ == nullptr) return nullptr;
    // Native SUB/LEA addresses wrap at 32 bits. Pointer subtraction would add
    // an unrelated-object restriction to this format-level row arithmetic.
    const unsigned rowOffset = static_cast<unsigned>(reinterpret_cast<std::uintptr_t>(row)
                             - reinterpret_cast<std::uintptr_t>(track_) - sizeof(CameraCutTrack));
    const int current = __builtin_bit_cast(int, rowOffset) / static_cast<int>(sizeof(CameraTrackNode));
    const int wanted = current + (forward != 0 ? 1 : -1);
    const int last = track_->count - 1;
    int bounded = wanted > 0 ? wanted : 0;
    if (last < bounded) bounded = last;
    if (wanted != bounded) return nullptr;
    const std::uintptr_t address = reinterpret_cast<std::uintptr_t>(track_) + sizeof(CameraCutTrack)
                           + static_cast<unsigned>(wanted) * sizeof(CameraTrackNode);
    return reinterpret_cast<CameraTrackNode*>(address);
}
int CameraTrackRows::FindCopiedKey(unsigned valueBits) const {
    if (track_ == nullptr) return 0;
    // The native stdcall seam PUSHes a raw copy for the accepted thiscall
    // search. Its FCOMP reads that copy, not this seam's original formal.
    float key;
    __builtin_memcpy(&key, &valueBits, sizeof(key));
    return track_->FindSegment(key);
}
CameraTrackNode* NFS_STDCALL StepCameraTrackRow(
    const CameraTrackNode* row, unsigned forward, const CameraCutTrack* track) {
    return CameraTrackRows(track).StepFrom(row, forward);
}
int NFS_STDCALL FindCameraTrackRow(unsigned valueBits, const CameraCutTrack* track) {
    return CameraTrackRows(track).FindCopiedKey(valueBits);
}
} // namespace nfs::camera

NFS_BIND_CODE(0x0046E5E0, nfs::camera::StepCameraTrackRow);
NFS_DIAGNOSTIC_CODE(0x0046E5E0, nfs::camera::StepCameraTrackRow);
NFS_BIND_CODE(0x0046E4D0, nfs::camera::FindCameraTrackRow);
NFS_DIAGNOSTIC_CODE(0x0046E4D0, nfs::camera::FindCameraTrackRow);
