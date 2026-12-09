#pragma once

namespace nfs::render {

struct SceneView;

// Draws the frontend car ring, including its reflected placement.
class FrontendSceneRenderer final {
public:
    static void RenderCars(SceneView* view, void* reflectionContext);

private:
    friend struct FrontendSceneRendererEntries;
    static void RenderArguments(SceneView* const volatile& view,
                                void* const volatile& reflectionContext);
};

}  // namespace nfs::render
