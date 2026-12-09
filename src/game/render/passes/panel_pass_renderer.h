#pragma once

namespace nfs::render {

class PanelPassRenderer final {
public:
    static long Render(void* surface, int mode, const void* textures,
                       const unsigned* tints, unsigned blend, unsigned source,
                       unsigned destination, unsigned vertexWord);

private:
    struct RenderArguments;
    struct Workspace;
    friend struct PanelPassRendererEntries;
    static long RenderBorrowed(RenderArguments& arguments);
    static void PrepareTarget(RenderArguments& arguments, Workspace& work);
    static int BuildQuad(RenderArguments& arguments, Workspace& work);
    static void* Begin(RenderArguments& arguments, Workspace& work, int& layers);
    static void BindLayers(void* shader, RenderArguments& arguments,
                           Workspace& work, int layers);
    static void Draw(void* shader, Workspace& work);
    static long RestoreView(Workspace& work);
};

}  // namespace nfs::render
