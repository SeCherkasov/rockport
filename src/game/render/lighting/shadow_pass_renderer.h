#pragma once

namespace nfs::render {

class ShadowPassRenderer final {
public:
    static long Render(void* view, void* culling);

private:
    struct RenderArguments;
    friend struct ShadowPassRendererEntry;
    static long RenderBorrowed(RenderArguments& arguments);
    static void ApplyBias();
    static long RestoreStates();
};

}  // namespace nfs::render
