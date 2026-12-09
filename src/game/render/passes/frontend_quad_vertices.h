#pragma once

namespace nfs::render {
// Packed ePoly vertex data before the renderer's texture and pipeline state.
struct FrontendQuadShape {
    float position[4][4];
    float uv[2][4][2];
    unsigned colour[4];
    unsigned char flags, kind, padding[2];
};
static_assert(sizeof(FrontendQuadShape) == 0x94);

struct FrontendQuadVertex {
    float x, y, depth;
    unsigned colour;
    float uv[2][2];
};
static_assert(sizeof(FrontendQuadVertex) == 32);
struct QuadTextureSize { short width, height; };

struct QuadSampleRange { float first, last; };
QuadSampleRange SurfaceSampleRange(unsigned extent);
void SetTintedSurfaceQuad(FrontendQuadShape&, unsigned width, unsigned height, unsigned colour);
void BuildFrontendQuad(const FrontendQuadShape&, float horizontalScale, float verticalScale,
                       FrontendQuadVertex (&out)[4]);
void AdjustFrontendTexels(FrontendQuadVertex (&vertices)[4], QuadTextureSize first,
                          const QuadTextureSize* second);
}
