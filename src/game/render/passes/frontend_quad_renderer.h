#pragma once
#if defined(__x86_64__)
#include "game/render/passes/frontend_quad_publication.h"
#else
#pragma once

namespace nfs::render {

class FrontendQuadRenderer final {
public:
    static void Render(void* quad, void* texture, unsigned mode);
    static void DrawLetterbox();

private:
    struct RenderArguments;
    struct Workspace;
    friend struct FrontendQuadRendererEntry;
    static void RenderBorrowed(RenderArguments& arguments);
    static void BuildVertices(unsigned char* quad, Workspace& work);
    static void AdjustTexture(void* texture, Workspace& work);
    static void ConfigureLayout(Workspace& work);
    static void ConfigureStencil(unsigned char* quad, bool hashed, Workspace& work);
    static void Draw(Workspace& work);
};

}  // namespace nfs::render

#endif
