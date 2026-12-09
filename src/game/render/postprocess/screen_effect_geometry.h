#pragma once
#include "game/render/passes/frontend_quad_vertices.h"
#include "game/world/weather/rain_drop_state.h"
namespace nfs::render {
struct RainVertex { float x, y, z; unsigned colour; float u, v; };
using world::RainDropRecord;
struct RainDropPass {
    virtual int Count() const = 0;
    virtual const RainDropRecord& Record(int index) const = 0;
    virtual void SetFade(float value) = 0;
    virtual void SetLocalCenter(float (&center)[4]) = 0;
    virtual float Aspect() const = 0;
    virtual void Draw(const RainVertex (&vertices)[4]) = 0;
};
void RenderRainDrops(RainDropPass& pass);

struct ScreenRectangle { float x, y, width, height; };
struct ScreenQuad { float position[4][4]; float uv[4][2]; unsigned colour[4]; };
void CenterBlurRectangle(ScreenRectangle& rect);
void BuildBlurRectangle(const ScreenRectangle& rect, float scaleU, float scaleV, ScreenQuad& quad);
void SetBlurSurfaceQuad(const ScreenRectangle& centered, float scaleU, float scaleV, FrontendQuadShape& shape);
unsigned TreatmentColour(const float* channels, float mix, float level, float& retained);
}
