#pragma once

namespace nfs::camera {

struct CameraBlendGraph {
    const float* points;
    int count;
};
static_assert(sizeof(CameraBlendGraph) == 8);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern CameraBlendGraph cameraBlendGraph;
#endif

[[gnu::always_inline]] inline CameraBlendGraph* BlendGraph() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return &cameraBlendGraph;
#else
    return reinterpret_cast<CameraBlendGraph*>(0x009111f0u);
#endif
}

void InitializeCameraBlendGraph();

}  // namespace nfs::camera
