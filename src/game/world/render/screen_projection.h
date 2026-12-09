#pragma once

namespace nfs::render {
struct SceneView;
}
namespace nfs::world {
// Native projection owners borrow the actual view and live viewport words.
struct ScreenProjectionView {
    const render::SceneView& view;
    const volatile int& width;
    const volatile int& height;
};
struct ScreenPointEnvironment {
    const volatile int& flow;
    const volatile unsigned char& enabled;
    const float* point;
};
struct ScreenPointState {
    ScreenProjectionView& projection;
    float x;
    float y;
    const ScreenPointEnvironment& environment;
};
void ProjectScreenPoint(const ScreenProjectionView&, float* output, const float* point);
void UpdateScreenPoint(ScreenPointState&);
#if defined(__x86_64__)
void eViewPlatInterface_GetScreenPosition(void* self, void* result, const void* point);
void UpdateScreenPoint_73d0c0(void* self);
#endif
} // namespace nfs::world
