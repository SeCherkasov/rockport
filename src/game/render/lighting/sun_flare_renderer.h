#pragma once
#if defined(__x86_64__)
#include "game/render/lighting/sun_flare_native.h"
#else
#pragma once

namespace nfs::render {
struct SceneView;

// Projects the sun and renders the profile's textured flare records.
class SunFlareRenderer final {
public:
    static void Render(void* probe, SceneView& view);

private:
    friend struct SunFlareRendererEntry;
    struct RenderArguments;
    struct Workspace;
    struct Flare;

    static long RenderBorrowed(void* probe, RenderArguments& arguments);
    static void Project(void* probe, RenderArguments&, Workspace&);
    static void Begin(void* probe, Workspace&);
    static void SelectSpan(Flare* flares, Workspace&, bool xbox);
    static void DrawFlares(Flare* flares, RenderArguments&, Workspace&, bool xbox);
    static void InitializeQuad(Workspace&);
    static long End();
};
}  // namespace nfs::render

#endif
