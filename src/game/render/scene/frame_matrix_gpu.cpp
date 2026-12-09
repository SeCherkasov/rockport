#include "game/render/scene/frame_matrix_publication.h"
#include "platform/render/materials.h"
#include "platform/render.h"
namespace nfs::render {
FrameShaderBinding& PlatformFrameMatrixServices::CurrentShader(){return *shader;}
void PlatformFrameMatrixServices::DeviceMatrix(platform::render::SceneMatrix kind,const void* matrix) {
    platform::render::SetSceneMatrix(device,kind,0,matrix);
}
void PlatformFrameMatrixServices::Matrix(FrameMatrixParameter parameter,const void* matrix) {
    auto& binding=CurrentShader();
    platform::render::MaterialSetMatrix(binding.material,binding.parameters[static_cast<unsigned>(parameter)],matrix);
}
void PlatformFrameMatrixServices::Vector(FrameMatrixParameter parameter,const void* vector) {
    auto& binding=CurrentShader();
    auto* handle=binding.parameters[static_cast<unsigned>(parameter)];
    if(parameter==FrameMatrixParameter::LocalEyePosition) {
        const auto* prepared=platform::render::MaterialDrawParameterHandles(binding.material);
        if(prepared&&prepared->localEyePosition)handle=prepared->localEyePosition;
    }
    platform::render::MaterialSetVector(binding.material,handle,vector);
}
}
