#pragma once

namespace nfs::render {

struct SceneView;

class WorldSceneRenderer {
public:
    static void RenderModels(SceneView* view, int flags);

private:
    friend struct WorldSceneRendererEntries;
    static void RenderArguments(SceneView* const volatile& view,
                                const volatile int& flags);
};

}  // namespace nfs::render
