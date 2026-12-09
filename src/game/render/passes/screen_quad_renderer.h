#pragma once

namespace nfs::render {

class ScreenQuadRenderer final {
public:
    static void Render(void* texture, unsigned reciprocalW, unsigned source, unsigned destination);

private:
    struct RenderArguments;
    struct Workspace;
    friend struct ScreenQuadRendererEntry;
    static void RenderBorrowed(RenderArguments& arguments);
    static void BuildQuad(Workspace& work);
    static void* BeginView(void* owner, Workspace& work);
    static void BindTexture(RenderArguments& arguments);
    static void Draw(Workspace& work);
    static void RestoreView(void* matrices, Workspace& work);
};

}  // namespace nfs::render
