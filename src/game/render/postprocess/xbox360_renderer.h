#pragma once
#include "game/render/passes/xbox360_treatment.h"

namespace nfs::render { struct SurfaceBinding; struct SceneView; }
namespace nfs::platform::render::native { enum class ProfilePreparation:unsigned; }
namespace nfs::render::xbox360 {
struct QuadInputs {
    unsigned renderWidth, renderHeight, viewHeight;
    bool secondView;
    Vector motion; // left X, top Y, right X, bottom Y from the motion producer
};
bool BuildTreatmentQuad(const QuadInputs&, std::array<FullscreenVertex,4>&);

// Native handles remain owned by their target/texture producers. The ASI uses
// the rasterizer's raw INTZ depth directly (allocation at RVA35366).
struct NativeFrame {
    void* scene;
    void* encodedDepth;
    void* vignette;
    void* destination;
    bool depthEncodingVerified;
    std::array<FullscreenVertex,4> vertices;
    // Optional unresolved native surface; ordinary external callers keep null.
    void* depthSource = nullptr;
    // Native x64 can run the HDR/VT stage while complete scene-profile
    // readiness remains pending; the material bank is deliberately unchanged.
    bool isolatedNativeTreatment = false;
};
struct LiveParameters {
    TreatmentParameters visual;
    VisualLookInputs look;
    float cameraB4, cameraB8;
    float middleGray, brightThreshold, bloomScale;
    float deltaSeconds, overrideLuminance;
    unsigned flowState;
};
// Records the complete Xbox chain only when all explicit resources/contracts
// are present. Called inside an open native frame, outside material passes.
// PC and incomplete Xbox frames return false without replacing their pass.
// Per-device ownership is removed by native's reset/destruction lifecycle hook.
bool RenderNativeFrame(void* nativeDevice, const ShaderCode&, const NativeFrame&, const LiveParameters&);
// Drop borrowed game resources before their owners drain them at shutdown.
// The native lifecycle callback remains responsible for deleting the owner.
void ReleaseGameResources(void* nativeDevice);
// Transactional frame bank. Prepare precedes changing any live game slot;
// EndMainScene restores the PC bank after the final HDR-to-display copy.
bool BeginMainScene(void* nativeDevice, SurfaceBinding&, void* treatment);
platform::render::native::ProfilePreparation PrepareProfileTargets(void* nativeDevice);
// Late phase, after private profile texture packs have completed loading.
platform::render::native::ProfilePreparation PrepareProfileMaterialTextures(void* nativeDevice);
bool ProfileTargetsReady(void* nativeDevice);
void EndMainScene(void* nativeDevice);
// Restores borrowed game slots on native unwind, without copying a partial frame.
void RestoreMainScene(void* nativeDevice);
bool RenderBlendedTreatment(void* nativeDevice, void* treatment, unsigned char direct);
void* NormalVolumeTexture(void* nativeDevice);
void* NoiseVolumeTexture(void* nativeDevice);
bool ReadProfileAdaptedLuminance(void* nativeDevice,float& value);
} // namespace nfs::render::xbox360
