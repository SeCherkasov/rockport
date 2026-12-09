#pragma once

#include <cstddef>

namespace nfs::render {

struct CubeMapTargetSlots {
    static constexpr unsigned FaceCount = 6;
    void* renderTexture;
    void* faceSurfaces[FaceCount];
    void* depthSurfaces[FaceCount];
    void* managedTexture;
};
static_assert(offsetof(CubeMapTargetSlots, faceSurfaces) == 0x4);
static_assert(offsetof(CubeMapTargetSlots, depthSurfaces) == 0x1c);
static_assert(offsetof(CubeMapTargetSlots, managedTexture) == 0x34);
static_assert(sizeof(CubeMapTargetSlots) == 0x38);

// Builds the shared cube texture and the six per-face depth targets.
class CubeMapTargets final {
public:
    static unsigned Create();
    // Freeze the dynamic cube once before its six render targets are updated.
    // Cube draws sample this separate image; main/RVM draws use renderTexture.
    static bool PrepareSamplingSnapshot();
    static void* SamplingSnapshot() { return samplingSnapshot_; }
    static void ReleaseSamplingSnapshot();
    static CubeMapTargetSlots& Slots() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return slots_;
#else
        return *reinterpret_cast<CubeMapTargetSlots*>(0x00982A30u);
#endif
    }

private:
    static CubeMapTargetSlots slots_;
    static void* samplingSnapshot_;

    static void ResetSlots();
    static long AllocateTextures(unsigned edge, unsigned managedEdge);
    static long AttachFaces(unsigned edge);
    static unsigned DisableAndRelease();
};

}  // namespace nfs::render
