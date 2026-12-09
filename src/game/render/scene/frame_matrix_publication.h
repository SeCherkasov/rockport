#pragma once
#include "platform/render/scene_inputs.h"
#include <cstddef>
namespace nfs::platform::render {struct Material; struct MaterialParameter;}
namespace nfs::render {
struct SceneView;
enum class FrameMatrixParameter : unsigned {
    LocalEyePosition, LocalLightDirection, ShadowTransform, LocalWorld,
    WorldView, WorldViewProjection, Count
};
struct FrameShaderBinding {
    unsigned format;
    bool usesShaderProgram;
    platform::render::Material* material;
    platform::render::MaterialParameter* parameters[static_cast<unsigned>(FrameMatrixParameter::Count)];
};
// The renderer owns bindings and can replace them during any GPU call.
struct FrameMatrixServices {
    virtual FrameShaderBinding& CurrentShader()=0;
    virtual void DeviceMatrix(platform::render::SceneMatrix kind,const void* matrix)=0;
    virtual void Matrix(FrameMatrixParameter parameter,const void* matrix)=0;
    virtual void Vector(FrameMatrixParameter parameter,const void* vector)=0;
    virtual ~FrameMatrixServices()=default;
};
struct FrameMatrixCache {
    const void* transform;
    const FrameShaderBinding* shader;
    int viewIndex;
};
struct FrameMatrixCounters {
    unsigned transformRequests,defaultTransformRequests,viewChanges,transformChanges;
};
struct FrameMatrixEnvironment {
    SceneView* views;
    unsigned viewCount;
    const void* defaultWorld;
    const volatile unsigned char* alternateProjection;
    const bool& xboxProfile;
    const float* lightDirection;
    const float* shadowViewProjection;
    FrameMatrixCache& cache;
    FrameMatrixCounters& counters;
    FrameMatrixServices& services;
};
struct FrameMatrixArguments {const void* volatile transform; volatile int viewIndex;};
void PublishFrameMatrices(FrameMatrixEnvironment&,FrameMatrixArguments&);
void InvalidateFrameMatrices(FrameMatrixCache&);
}

namespace nfs::render {
// Direct publication to the renderer's current material and graphics device.
class PlatformFrameMatrixServices final : public FrameMatrixServices {
    FrameShaderBinding* const volatile& shader;
    void* const volatile& device;
public:
    PlatformFrameMatrixServices(FrameShaderBinding* const volatile& shader,
        void* const volatile& device):shader(shader),device(device){}
    FrameShaderBinding& CurrentShader() override;
    void DeviceMatrix(platform::render::SceneMatrix,const void*) override;
    void Matrix(FrameMatrixParameter,const void*) override;
    void Vector(FrameMatrixParameter,const void*) override;
};
}
