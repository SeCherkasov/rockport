#pragma once
#include "game/world/weather/rain_frame.h"
#include "game/world/weather/track_boundary.h"
#include "game/render/passes/record_quad_publication.h"
#include <span>
namespace nfs::world {
struct RainVertex { float x,y,z; unsigned colour; float u,v; };
static_assert(sizeof(RainVertex)==24);
// A borrowed, mapped quad buffer. Allocation, material selection and submission
// belong to the renderer; these methods must not replace any vertex arithmetic.
class RainBatchServices {
public:
    virtual float* AllocateMatrix()=0;
    virtual std::span<RainVertex> Begin(unsigned view,void* texture,const float* matrix,unsigned quads)=0;
    virtual void End(unsigned writtenVertices)=0;
    virtual ~RainBatchServices()=default;
};
class RainBoundaryServices {
public:
    // The first live list element, after the original virtual readiness query.
    virtual const float* FirstAnchor()=0;
    virtual const TrackBoundaryView* FindBoundary(const float* point,int kind)=0;
    virtual ~RainBoundaryServices()=default;
};
struct RainScatterState {
    const TrackBoundaryView* zone;
    short zoneKind;
    float bounds[4]; // xMin, yMin, xMax, yMax
    float edges[2][2][2];
    float curtain[4][4],span;
    float direction[3];
    std::array<std::span<RainFramePoint>,2> points;
    unsigned quad[37]; // Persistent 6BE750 record, including its unchanged UVs.
};
struct RainRenderEnvironment {
    const volatile unsigned& enabled;
    const volatile unsigned& drawRain;
    const volatile int& gameMode;
    const float* heading;
    const float* position;
    const volatile unsigned& view;
    void* const volatile& texture;
    const volatile float& curtainHeight;
    unsigned& randomSeed;
    RainBatchServices& batches;
    RainBoundaryServices& boundaries;
    render::RecordQuadEnvironment& quads;
};
void PublishRainBatch(RainFrameState&,RainScatterState&,RainRenderEnvironment&);
// Falling drops alone use the same geometric publication without the separate
// sheltered-boundary curtain owner's record-quad services.
void PublishFallingRainBatch(RainFrameState&,const float heading[3],unsigned colour,
                            unsigned view,void* texture,RainBatchServices&);
void ProbeRainBoundary(RainScatterState&,RainRenderEnvironment&);
void PublishRainFacingSegment(RainScatterState&,RainScatterState* sink,RainRenderEnvironment&);
void PlaceRainScatterPoint(RainFrameState&,RainScatterState&,unsigned index,bool lowered,RainRenderEnvironment&);
void RenderRainScatter(RainFrameState&,RainScatterState&,float fraction,RainRenderEnvironment&);
}
