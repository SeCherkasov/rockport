#pragma once

#include <cstddef>

#include "core/opaque.h"

namespace nfs::render {

struct LightContext;

// The view array and constructor both use a 0x70-byte record. Camera and
// platform storage are borrowed; the mover ring is embedded at +0x44.
struct __attribute__((may_alias)) SceneView {
    void* volatile platform;
    int volatile index;
    unsigned char volatile enabled;
    unsigned char unknown09[3];
    float volatile projectionScale;
    unsigned char unknown10[8];
    float volatile unknown18;
    unsigned char unknown1c[8];
    unsigned volatile minimumPixelSize;
    unsigned char unknown28[0x18];
    void* volatile camera;
    void* volatile firstCameraMover;
    void* volatile lastCameraMover;
    unsigned volatile unknown4c;
    unsigned volatile unknown50;
    unsigned volatile unknown54;
    unsigned char unknown58[4];
    LightContext* volatile lighting;
    void* volatile unknown60;
    void* volatile unknown64;
    void* volatile unknown68;
    void* volatile unknown6c;

    void Initialize();
    void PrepareLighting();
    int ProjectedSphereSize(const float* centre, float radius);
    // View classifier: outside=0, intersecting=1, inside=2. Matrix may be null.
    int ClassifyBounds(const void* lowest, const void* highest, const void* matrix);
    void AttachCameraMover(void* mover);
    unsigned DetachCameraMover(void* mover);
    // Recompute the shared mode from the three player-view mover rings.
    static unsigned __attribute__((noipa, force_align_arg_pointer)) UpdateCameraMode();
};

#if !defined(__x86_64__)
static_assert(offsetof(SceneView, platform) == 0);
static_assert(offsetof(SceneView, index) == 4);
static_assert(offsetof(SceneView, enabled) == 8);
static_assert(offsetof(SceneView, projectionScale) == 0xc);
static_assert(offsetof(SceneView, unknown10) == 0x10);
static_assert(offsetof(SceneView, unknown18) == 0x18);
static_assert(offsetof(SceneView, unknown1c) == 0x1c);
static_assert(offsetof(SceneView, minimumPixelSize) == 0x24);
static_assert(offsetof(SceneView, unknown28) == 0x28);
static_assert(offsetof(SceneView, camera) == 0x40);
static_assert(offsetof(SceneView, firstCameraMover) == 0x44);
static_assert(offsetof(SceneView, lastCameraMover) == 0x48);
static_assert(offsetof(SceneView, unknown4c) == 0x4c);
static_assert(offsetof(SceneView, unknown50) == 0x50);
static_assert(offsetof(SceneView, unknown54) == 0x54);
static_assert(offsetof(SceneView, unknown58) == 0x58);
static_assert(offsetof(SceneView, lighting) == 0x5c);
static_assert(offsetof(SceneView, unknown60) == 0x60);
static_assert(offsetof(SceneView, unknown64) == 0x64);
static_assert(offsetof(SceneView, unknown68) == 0x68);
static_assert(offsetof(SceneView, unknown6c) == 0x6c);
static_assert(sizeof(SceneView) == 0x70);
#endif

class SceneViewRegistry {
public:
    static constexpr unsigned Count = 24;
    static SceneView* Get(unsigned index) {
        // The original index calculation wraps at 32 bits; some callers test
        // the resulting address before dereferencing it.
#if defined(__x86_64__)
        return Data() + index;
#else
        const unsigned base = ::nfs::Opaque(reinterpret_cast<unsigned>(Data()));
        return reinterpret_cast<SceneView*>(base + index * static_cast<unsigned>(sizeof(SceneView)));
#endif
    }
    static SceneView& Primary() { return Data()[1]; }
    static SceneView& Secondary() { return Data()[2]; }
    static SceneView& Rear() { return Data()[3]; }
    static SceneView& PlayerEffect() { return Data()[4]; }
    static SceneView& Reflection() { return Data()[8]; }
    static constexpr unsigned FirstShadow = 15;
    static constexpr unsigned FirstCubeFace = 18;
    static SceneView* Data() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return views_;
#else
        return reinterpret_cast<SceneView*>(0x009195e0u);
#endif
    }

private:
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    alignas(16) static SceneView views_[Count] __asm__("render_scene_views");
#endif
};

}  // namespace nfs::render
