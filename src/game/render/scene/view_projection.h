#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::camera {
struct CameraFrame;
}

namespace nfs::render {

struct SceneView;
struct ViewProjectionArguments;

struct __attribute__((may_alias)) ProjectionMatrix {
    float volatile elements[16];
};

struct __attribute__((may_alias)) FrustumPlane {
    float volatile coefficients[4];
};

// The projection and frustum data for one platform slot.
struct __attribute__((may_alias)) ViewProjectionPrefix {
    ProjectionMatrix view;
    ProjectionMatrix projection;
    ProjectionMatrix viewProjection;
    ProjectionMatrix offsetProjection;
    ProjectionMatrix offsetViewProjection;
    FrustumPlane planes[6];
};

static_assert(sizeof(ProjectionMatrix) == 0x40);
static_assert(sizeof(FrustumPlane) == 0x10);
static_assert(offsetof(ViewProjectionPrefix, projection) == 0x40);
static_assert(offsetof(ViewProjectionPrefix, viewProjection) == 0x80);
static_assert(offsetof(ViewProjectionPrefix, offsetProjection) == 0xc0);
static_assert(offsetof(ViewProjectionPrefix, offsetViewProjection) == 0x100);
static_assert(offsetof(ViewProjectionPrefix, planes) == 0x140);
static_assert(sizeof(ViewProjectionPrefix) == 0x1a0);

class CameraPlatformState final {
public:
    static camera::CameraFrame* RearViewFrame();
    static ViewProjectionPrefix* ProjectionForView(unsigned index);
    static float* SavedDeviceViewMatrix();
};

struct ProjectionConfiguration {
    float nearOverride = 0.0f;
    float farOverride = 0.0f;
    bool extractFrustum = true;
};

// Live renderer settings captured by the caller before projection publication.
struct ProjectionEnvironment {
    bool xbox360;
    int screenWidth;
    int screenHeight;
    int backbufferWidth;
    int backbufferHeight;
    int targetWidth;
    int targetHeight;
};

class ViewProjection final {
public:
    static void NFS_THISCALL BiasPlacementForDepth(
        SceneView* view, void* placement, unsigned scaleBits);
    // Storage is explicit: callers may hold it across a camera update.
    static void Configure(ViewProjectionPrefix& storage, SceneView& view,
                          const ProjectionConfiguration& configuration);
#if defined(__x86_64__)
    static void Configure(ViewProjectionPrefix& storage, SceneView& view,
                          const ProjectionConfiguration& configuration,
                          const ProjectionEnvironment& environment);
#endif
    static void ExtractFrustumPlanes(ViewProjectionPrefix& storage);
    static void BuildOffsetProjection(ViewProjectionPrefix& storage);

private:
    friend struct ViewProjectionEntries;
    static void ConfigureArguments(ViewProjectionPrefix& storage,
                                   ViewProjectionArguments& arguments);
};

}  // namespace nfs::render
