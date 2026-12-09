#pragma once

namespace nfs::render {

struct SceneView;

// Fits a light-space projection to the view frustum and collected scenery
// bounds, renders its depth contents, and publishes the texture transform.
class ShadowDepthRenderer {
public:
    static void Render(SceneView& view, void* culling, int index, int unused = 1);

private:
    friend struct ShadowDepthRendererEntry;
    struct RenderArguments;
    struct Workspace;
    struct PointSpan;
    struct DepthPass;

    static void RenderBorrowed(RenderArguments& arguments);
    static void RunDepthPass(void* payload);
    static void ReleaseDepthPoints(void* payload);
    static void PrepareLightCamera(RenderArguments&, SceneView&, int, Workspace&);
    static void PrepareFrusta(RenderArguments&, Workspace&);
    static void CollectPoints(Workspace&);
    static PointSpan BuildLightBasis(RenderArguments&, Workspace&);
    static void FitLightProjection(PointSpan, Workspace&);
    static void ComposeProjection(RenderArguments&, Workspace&);
    static void PublishMatrices(SceneView&, Workspace&);
    static void RenderWorld(SceneView&);
    static void RenderScenery(RenderArguments&, SceneView&);
    static void RenderVehicles(RenderArguments&, SceneView&);
    static void PublishTextureTransform(SceneView&, Workspace&);
    static void ClosePass();
};

}  // namespace nfs::render
