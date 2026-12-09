#pragma once
#include "game/render/passes/frontend_quad_publication.h"
#include "game/render/postprocess/screen_effect_geometry.h"

namespace nfs::render {
void DrawTintedSurfaceQuad(FrontendQuadEnvironment& environment, FrontendQuadShape& workspace,
                           unsigned width, unsigned height, unsigned colour);
void DrawBlurSurfaceQuad(FrontendQuadEnvironment& environment, FrontendQuadShape& workspace,
                         const ScreenRectangle& centered, float scaleU, float scaleV);
}
