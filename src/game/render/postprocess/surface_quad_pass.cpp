#include "game/render/postprocess/surface_quad_pass.h"

namespace nfs::render {
void DrawTintedSurfaceQuad(FrontendQuadEnvironment& environment, FrontendQuadShape& workspace,
                           unsigned width, unsigned height, unsigned colour) {
    SetTintedSurfaceQuad(workspace, width, height, colour);
    FrontendQuadArguments arguments{&workspace, nullptr, 0};
    PublishFrontendQuad(environment, arguments);
}

void DrawBlurSurfaceQuad(FrontendQuadEnvironment& environment, FrontendQuadShape& workspace,
                         const ScreenRectangle& centered, float scaleU, float scaleV) {
    workspace.flags = 0;
    SetBlurSurfaceQuad(centered, scaleU, scaleV, workspace);
    FrontendQuadArguments arguments{&workspace, nullptr, 0};
    PublishFrontendQuad(environment, arguments);
}
}
