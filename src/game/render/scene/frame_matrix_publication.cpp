#include "game/render/scene/frame_matrix_publication.h"
#include "game/render/scene/scene_view.h"
#include "game/render/scene/view_projection.h"
#include "game/math/geometry/native_legacy_geometry.h"
#include "game/camera/controllers/camera_aim_frame.h"
#include "platform/render/math.h"
#include <cstring>
namespace nfs::camera {void* InvertRigidTransform_6bde60(void*,const void*);}
namespace nfs::render {
namespace {
bool Has(FrameShaderBinding& shader,FrameMatrixParameter parameter) {
    return shader.parameters[static_cast<unsigned>(parameter)]!=nullptr;
}
void CameraVectors(FrameMatrixEnvironment& env,SceneView& view,const void* transform) {
    auto& shader=env.services.CurrentShader();
    const bool eye=Has(shader,FrameMatrixParameter::LocalEyePosition);
    const bool light=Has(shader,FrameMatrixParameter::LocalLightDirection);
    if(!eye&&!light) return;
    const auto* const source=static_cast<const unsigned char*>(view.camera);
    float eyePosition[4];
    std::memcpy(eyePosition,source+0x40,12); eyePosition[3]=1;
    alignas(16) float inverse[16],local[4];
    camera::InvertRigidTransform_6bde60(inverse,transform);
    platform::render::Vec4Transform(local,eyePosition,inverse);
    if(eye) env.services.Vector(FrameMatrixParameter::LocalEyePosition,local);
    if(light) {
        platform::render::Vec4Transform(local,env.lightDirection,inverse);
        math::NormaliseThree(local,local);
        env.services.Vector(FrameMatrixParameter::LocalLightDirection,local);
    }
}
void ShadowTransform(FrameMatrixEnvironment& env,const void* transform) {
    auto& shader=env.services.CurrentShader();
    switch(shader.format) {
    case 25:case 26:case 28:
        if(!env.xboxProfile||!Has(shader,FrameMatrixParameter::ShadowTransform)) break;
        [[fallthrough]];
    case 0:case 1:case 3:case 4:case 5:case 0x12: {
        alignas(16) float shadow[16];
        platform::render::MatrixMultiply(shadow,transform,env.shadowViewProjection);
        env.services.Matrix(FrameMatrixParameter::ShadowTransform,shadow);
        break;
    }
    default:break;
    }
}
}
void PublishFrameMatrices(FrameMatrixEnvironment& env,FrameMatrixArguments& arguments) {
    const void* const transform=arguments.transform;
    const int viewIndex=arguments.viewIndex;
    if(static_cast<unsigned>(viewIndex)>=env.viewCount||!transform) return;
    const bool alternate=env.alternateProjection&&*env.alternateProjection!=0;
    ++env.counters.transformRequests;
    if(transform==env.defaultWorld) ++env.counters.defaultTransformRequests;
    auto* shader=&env.services.CurrentShader();
    if(transform==env.cache.transform&&shader==env.cache.shader&&viewIndex==env.cache.viewIndex) return;
    auto& view=env.views[viewIndex];
    const auto* const matrices=static_cast<const ViewProjectionPrefix*>(view.platform);
    const auto* const projection=alternate?&matrices->offsetProjection:&matrices->projection;
    const auto* const combined=alternate?&matrices->offsetViewProjection:&matrices->viewProjection;
    const bool changedView=viewIndex!=env.cache.viewIndex;
    if((changedView||shader!=env.cache.shader)&&!shader->usesShaderProgram) {
        env.services.DeviceMatrix(platform::render::SceneMatrix::View,&matrices->view);
        env.services.DeviceMatrix(platform::render::SceneMatrix::Projection,projection);
        shader=&env.services.CurrentShader();
    }
    if(changedView) {
        const unsigned changes=env.counters.viewChanges+1;
        env.cache.viewIndex=arguments.viewIndex;
        env.counters.viewChanges=changes;
    }
    ++env.counters.transformChanges;
    const bool worldView=Has(*shader,FrameMatrixParameter::WorldView);
    env.cache.shader=shader; env.cache.transform=transform;
    alignas(16) float product[16];
    if(worldView) {
        platform::render::MatrixMultiply(product,transform,&matrices->view);
        env.services.Matrix(FrameMatrixParameter::WorldView,product);
        shader=&env.services.CurrentShader();
    }
    if(Has(*shader,FrameMatrixParameter::LocalWorld)) {
        env.services.Matrix(FrameMatrixParameter::LocalWorld,transform);
        shader=&env.services.CurrentShader();
    }
    if(!shader->usesShaderProgram) {
        env.services.DeviceMatrix(platform::render::SceneMatrix::World,transform);
        shader=&env.services.CurrentShader();
    }
    if(shader->usesShaderProgram) {
        platform::render::MatrixMultiply(product,transform,combined);
        env.services.Matrix(FrameMatrixParameter::WorldViewProjection,product);
    }
    CameraVectors(env,view,transform);
    ShadowTransform(env,transform);
}
void InvalidateFrameMatrices(FrameMatrixCache& cache) {
    cache.shader=nullptr;cache.transform=nullptr;cache.viewIndex=-1;
}
}
