#pragma once

namespace nfs::render {
struct FrontendRenderWorkspace;
// Composes the frontend layers and optional in-game overlay.
class FrontendRenderer final {
public:
    static void Render(bool withOverlay);
private:
    friend struct FrontendRendererEntries;
    static void ConfigureTarget();
    static void* RenderLayers(FrontendRenderWorkspace& workspace);
    static void DrawOverlay(void* world);
    static void RenderArguments(const volatile unsigned& withoutOverlay);
};
}  // namespace nfs::render
