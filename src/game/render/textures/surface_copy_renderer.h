#pragma once

namespace nfs::render {

class SurfaceCopyRenderer final {
public:
    static void Render(void* surface, void* texture);

private:
    struct RenderArguments;
    struct Workspace;
    friend struct SurfaceCopyRendererEntry;
    static void RenderBorrowed(RenderArguments& arguments);
    static void* Prepare(void* surface, Workspace& work);
    static void BuildQuad(Workspace& work, unsigned width, unsigned height);
    static void Begin(void* shader, Workspace& work);
    static void Draw(void* shader, Workspace& work);
    static void RestoreView(Workspace& work);
};

}  // namespace nfs::render
