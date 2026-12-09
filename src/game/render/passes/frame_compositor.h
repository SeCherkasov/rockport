#pragma once

namespace nfs::render {
struct FrameCompositorState;

class FrameCompositor final {
public:
#if defined(__i386__)
    static void Render(bool blend);

private:
    struct RenderArguments;
    friend struct FrameCompositorEntries;
    static void RenderBorrowed(RenderArguments& arguments);
    static void FilterFrame();
    static void SetTextureFactor();
    static void DrawSurface(void* surface, bool tinted, int& token);
    static void ComposeSurfaces(RenderArguments& arguments, int& token);
    static void RestoreBackbuffer();
#else
    static void Render(const volatile unsigned char& blend,FrameCompositorState&);
#endif
};

}  // namespace nfs::render
