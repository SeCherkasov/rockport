#pragma once

namespace nfs::render {
struct SceneView;
struct SceneCullingWorkspace;

class SceneRenderer {
public:
    static void RenderFrame();

private:
    static void PrepareFrame(SceneCullingWorkspace& workspace);
    static bool RenderPlanarReflection(SceneCullingWorkspace& workspace);
    static void RenderEnvironmentViews(SceneCullingWorkspace& workspace);
    static void RenderRearView(SceneCullingWorkspace& workspace);
    static void RenderMainView(SceneCullingWorkspace& workspace, SceneView* view);
    static void ComposeFrame(SceneView* view);
};

}  // namespace nfs::render
