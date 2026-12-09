#pragma once

namespace nfs::render {

struct FlareGlowParameters;
struct SceneView;

class LightFlareRenderer final {
public:
    static int Render(SceneView& view, void* flare, const void* localWorld,
                      float intensity, int reflection, int kind, float height,
                      unsigned colourOverride, float sizeScale);

private:
    struct RenderArguments;
    struct Workspace;
    friend struct LightFlareRendererEntries;

    static int RenderBorrowed(RenderArguments& arguments);
    static void ConfigureReflectionRadius(RenderArguments& arguments);
    static void ResolveReflectionHeight(RenderArguments& arguments,
                                        Workspace& work, const void* matrix);
    static bool PlaceAndTestVisibility(RenderArguments& arguments, Workspace& work);
    static bool ApplyViewerFacing(RenderArguments& arguments, Workspace& work);
    static bool ApplyDistanceFade(RenderArguments& arguments, Workspace& work);
    static void PrepareCameraAxes(RenderArguments& arguments, Workspace& work);
    static void RenderGlowLayers(RenderArguments& arguments, Workspace& work);
    static void DrawGlowLayer(RenderArguments& arguments, Workspace& work,
                              const volatile FlareGlowParameters& glow);
    static void OrientQuadAxes(RenderArguments& arguments, Workspace& work);
    static unsigned PrepareQuadColour(RenderArguments& arguments, Workspace& work);
    static void SubmitQuad(RenderArguments& arguments, Workspace& work,
                            void* texture);
};

}  // namespace nfs::render
