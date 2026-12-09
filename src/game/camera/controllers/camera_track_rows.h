#pragma once
#include "core/original.h"

namespace nfs::camera {
struct CameraCutTrack;
struct CameraTrackNode;

// A borrowed view of the cut track's inline 0x84-byte row storage.
class CameraTrackRows {
public:
    explicit CameraTrackRows(const CameraCutTrack* track) : track_(track) {}
    CameraTrackNode* StepFrom(const CameraTrackNode* row, unsigned forward) const;
    int FindCopiedKey(unsigned valueBits) const;
private:
    const CameraCutTrack* track_;
};
CameraTrackNode* NFS_STDCALL StepCameraTrackRow(
    const CameraTrackNode* row, unsigned forward, const CameraCutTrack* track);
int NFS_STDCALL FindCameraTrackRow(unsigned valueBits, const CameraCutTrack* track);
} // namespace nfs::camera
