#pragma once

namespace nfs::render {

class BlendedPassRenderer final {
public:
    static void Render(void* parameters, unsigned char direct);

private:
    struct RenderArguments;
    struct Workspace;
    friend struct BlendedPassRendererEntries;
    static void RenderBorrowed(void* parameters, RenderArguments& arguments);
    static void Begin(void* effect, unsigned char direct, bool twoPass,
                      Workspace& work);
    static void BuildQuad(Workspace& work);
    static void RenderSecondPass(void* effect, RenderArguments& arguments,
                                 Workspace& work, int flipped);
    static void Finish(void* effect, Workspace& work);
};

}  // namespace nfs::render
