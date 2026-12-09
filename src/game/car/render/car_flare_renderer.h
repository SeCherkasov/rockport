#if defined(__x86_64__)
#include "game/car/render/car_flare_native.h"
#else
#pragma once

namespace nfs::render {
struct SceneView;
}
namespace nfs::world {
struct CarRenderInfo;
}

namespace nfs::car {

class CarFlareRenderer final {
public:
    static void Render(::nfs::world::CarRenderInfo& info,
        ::nfs::render::SceneView& view, const float* place, const void* pose,
        int flags, int headlights, int filter);

private:
    struct RenderArguments;
    struct LampState;
    friend struct CarFlareRendererEntries;
    static void RenderBorrowed(::nfs::world::CarRenderInfo& info,
                               RenderArguments& arguments);
    static bool PreparePose(::nfs::world::CarRenderInfo& info,
                            RenderArguments& arguments, LampState& state);
    static bool IsVisible(::nfs::world::CarRenderInfo& info,
                          RenderArguments& arguments, LampState& state);
    static void ConfigureLamps(::nfs::world::CarRenderInfo& info,
                               RenderArguments& arguments, LampState& state);
    static bool ResolveLevel(LampState& state, unsigned hash,
                             volatile float& level, bool& full);
    static void RenderLamps(::nfs::world::CarRenderInfo& info,
                            RenderArguments& arguments, LampState& state);
    static void RenderDynamicLight(RenderArguments& arguments, LampState& state);
};

}  // namespace nfs::car

#endif
