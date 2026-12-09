#pragma once

namespace nfs::render {

class OverlayQuadRenderer final {
public:
    static long Render(unsigned char* quad, void* owner, void* textureHolder, unsigned mode);

private:
    struct RenderArguments;
    friend struct OverlayQuadRendererEntry;
    static long RenderBorrowed(RenderArguments& arguments);
    static long Begin(void* shader, unsigned* passes);
    static long End(void* shader);
    static void BindTexture();
};

}  // namespace nfs::render
