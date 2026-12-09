#pragma once

namespace nfs::render {

class TintedSurfaceRenderer final {
public:
    static void Render(void* target, void* texture, unsigned colour,
                       unsigned char blend, unsigned source, unsigned destination,
                       unsigned char plain);

private:
    struct RenderArguments;
    struct Workspace;
    friend struct TintedSurfaceRendererEntry;
    static void RenderBorrowed(RenderArguments& arguments);
    static void* Begin(RenderArguments& arguments, Workspace& work);
    static void ResetMatrices(Workspace& work);
    static void BuildQuad(RenderArguments& arguments, Workspace& work);
    static void BindTexture(void* shader, RenderArguments& arguments);
    static void Finish(void* shader, Workspace& work);
};

}  // namespace nfs::render
