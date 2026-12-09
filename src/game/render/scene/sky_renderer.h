#pragma once

namespace nfs::render {
struct SceneView;

class SkyRenderer {
public:
    static void DrawLayers(SceneView* view, float blend, int mode);
    static void PrepareLayer(SceneView* view, int mode, float weight);

private:
    friend struct SkyRendererEntries;
    static void PrepareLayerArguments(SceneView* view, int mode,
                                      const volatile float& weight);
};
}  // namespace nfs::render
