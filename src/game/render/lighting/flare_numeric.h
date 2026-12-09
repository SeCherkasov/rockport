#pragma once
#include "game/render/lighting/flare_glow_parameters.h"
namespace nfs::world {struct WorldQueryScene;}
namespace nfs::render {
struct SceneView;
struct __attribute__((may_alias)) FlareRecord {
    unsigned unknown00[4];
    float position[3];
    volatile float reflectionHeight;
    float axis[3];
    signed char type;
    signed char flags;
    unsigned char unknown2e[2];
};
static_assert(sizeof(FlareRecord)==0x30);
struct FlareArguments {
    SceneView* volatile view;
    FlareRecord* volatile flare;
    const void* volatile localWorld;
    volatile float intensity;
    volatile int reflection,kind;
    volatile float height;
    volatile unsigned colourOverride;
    volatile float sizeScale;
};
struct FlareViewer {virtual const void* Camera()=0;virtual ~FlareViewer()=default;};
struct FlareServices {
    virtual FlareViewer* FirstViewer(SceneView&)=0;
    virtual void* Texture(int index)=0;
    virtual void* ReflectionTexture()=0;
    // Quad publication packs the original four positions/UVs/colours before
    // the shared frame matrix and material/GPU publication path.
    virtual void Quad(SceneView&,const void* polygon,void* texture)=0;
    virtual ~FlareServices()=default;
};
struct FlareEnvironment {
    const volatile int& enabled;
    const volatile int& flowState;
    const volatile float* reflectionBlend;
    const volatile float& reflectionLower;
    const volatile float& reflectionUpper;
    volatile float& reflectionRadius;
    const volatile float& ordinaryRadius;
    const volatile float& viewerFacingThreshold;
    const volatile float& nearSquared;
    const volatile float& farSquared;
    const volatile float& nearOrdinarySquared;
    const volatile float& farOrdinarySquared;
    const volatile float& reflectionStretchThreshold;
    const volatile float& rotationScale;
    volatile float& currentIntensity;
    volatile float& currentRotation;
    const volatile int& backbufferWidth;
    const volatile int& backbufferHeight;
    const FlareGlowLayerPair* layers;
    unsigned layerCount;
    const world::WorldQueryScene& world;
    FlareServices& services;
};
int RenderFlare(FlareEnvironment&,FlareArguments&);
}

namespace nfs::render {
struct RecordQuadEnvironment;
// Concrete composition of the numerical flare producer and the common
// polygon/matrix/GPU consumer. Owner/resource queries remain borrowed.
class FlareGpuServices final : public FlareServices {
    FlareServices& resources;
    RecordQuadEnvironment& pipeline;
public:
    FlareGpuServices(FlareServices& resources,RecordQuadEnvironment& pipeline):resources(resources),pipeline(pipeline){}
    FlareViewer* FirstViewer(SceneView&) override;
    void* Texture(int index) override;
    void* ReflectionTexture() override;
    void Quad(SceneView&,const void*,void*) override;
};
}
