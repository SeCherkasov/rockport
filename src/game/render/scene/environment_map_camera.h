#pragma once

#include <cstddef>
#include <span>

namespace nfs::camera {
struct CameraFrame;
}

namespace nfs::render {

struct SceneView;
struct EnvironmentMapCameraArguments;
struct EnvironmentMapContext;

// Placement can also borrow this six-view prefix through its original thiscall.
struct __attribute__((may_alias)) EnvironmentMapCamera {
    static constexpr unsigned kFaceCount = 6;
    using FrameBank = camera::CameraFrame[kFaceCount];

    SceneView* volatile views[kFaceCount];

    static EnvironmentMapCamera& Instance();
    static FrameBank& Frames();
    static void* BindViews();
    void Place(const float* eye, const float* target);
#if defined(__x86_64__)
    static void* BindViews(std::span<SceneView> views, std::span<void* const> surfaces);
    void Place(const float* eye, const float* target, EnvironmentMapContext&);
#endif

  private:
    friend struct EnvironmentMapCameraEntries;
    void PlaceArguments(EnvironmentMapCameraArguments& arguments);
};

static_assert(offsetof(EnvironmentMapCamera, views) == 0);
static_assert(sizeof(EnvironmentMapCamera) == 6 * sizeof(void*));

} // namespace nfs::render
