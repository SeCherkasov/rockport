#if defined(__x86_64__)
#include "game/render/lighting/outer_flare.h"
#else
#pragma once

namespace nfs::render {

struct SceneView;

class WorldFlareRenderer final {
public:
    static void Render(SceneView& view, int kind);

private:
    struct RendererArgs;
    friend struct WorldFlareRendererEntries;
    static void RenderArguments(RendererArgs& arguments);
    static void RenderVisibleGroups(SceneView& view, void* table, int kind);
    static void DrawGroup(SceneView& view, void* group, int kind);
};

}  // namespace nfs::render

#endif
