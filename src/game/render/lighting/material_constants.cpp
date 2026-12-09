#if defined(__i386__)
#include "game/render/lighting/material_constants.h"
#include "game/render/lighting/xbox360_light_materials.h"
#include "game/render/lighting/sky_lighting_state.h"
#include "game/render/shaders/shader_types.h"
#include "game/render/shaders/xbox360_material_parameters.h"
#include "game/render/profiles/graphics_profile_runtime.h"
#include "platform/render/native.h"
#include "platform/render/materials.h"
#include "platform/render/scene_inputs.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"
namespace nfs::render {
namespace {
template<class T>volatile T& At(void* object,unsigned offset) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(static_cast<unsigned char*>(object)+offset);
}
template<class T>volatile T& Global(unsigned address) {return At<T>(reinterpret_cast<void*>(address),0);}
MaterialLightingShader Shader(void*) {
    void* const owner=NFS_OBJ(bss_00982C80);
    return {At<int>(owner,offsetof(ShaderBase,formatIndex)),At<unsigned char>(owner,offsetof(ShaderBase,usesShaderProgram))};
}
bool Xbox(void*) {return platform::render::native::ActiveGraphicsProfile(NFS_OBJ(bss_00982BDC,.field_00))==GraphicsProfile::Xbox360;}
const volatile float* Sky(void*) {return &At<float>(ReadVolatileSkyLightingState(),0x60);}
bool Override(void*) {return *reinterpret_cast<void* volatile*>(NFS_AT(data_009017B8))!=nullptr;}
void Vector(void*,MaterialLightingParameter parameter,const float* value) {
    void* const store=At<void*>(NFS_OBJ(bss_00982C80),offsetof(ShaderBase,material));
    void* const table=At<void*>(NFS_OBJ(bss_00982C80),0x44);
    void* const key=At<void*>(table,unsigned(parameter)*sizeof(ShaderParam)+offsetof(ShaderParam,handle));
    platform::render::MaterialSetVector(static_cast<platform::render::Material*>(store),static_cast<platform::render::MaterialParameter*>(key),value);
}
void Scalar(void*,MaterialLightingParameter parameter,float value) {
    void* const store=At<void*>(NFS_OBJ(bss_00982C80),offsetof(ShaderBase,material));
    void* const table=At<void*>(NFS_OBJ(bss_00982C80),0x44);
    void* const key=At<void*>(table,unsigned(parameter)*sizeof(ShaderParam)+offsetof(ShaderParam,handle));
    platform::render::MaterialSetFloat(static_cast<platform::render::Material*>(store),static_cast<platform::render::MaterialParameter*>(key),value);
}
void Surface(void*,const platform::render::SurfaceLighting& value) {platform::render::SetSurfaceLighting(NFS_OBJ(bss_00982BDC,.field_00),value);}
void Tint(void*,unsigned value) {platform::render::SetSurfaceTint(NFS_OBJ(bss_00982BDC,.field_00),value);}
}
void MaterialConstants::Apply(const MaterialLightingParameters& original,unsigned flags) {
    void* const device=NFS_OBJ(bss_00982BDC,.field_00);
    const bool xbox=platform::render::native::ActiveGraphicsProfile(device)==GraphicsProfile::Xbox360;
    xbox360::LightMaterialCopy copy;
    const auto& parameters=xbox?xbox360::ResolveLightMaterial(original,copy):original;
    if(xbox) {
        auto* shader=static_cast<ShaderBase*>(NFS_OBJ(bss_00982C80));
        if(!shader||PublishXbox360LightMaterialParameters(*shader,&parameters)!=0)
            profiles::FailGraphicsProfileRuntime(device,"light material parameter producer missing");
    }
    MaterialLightingRuntime runtime{nullptr,Shader,Xbox,Sky,Override,
        *reinterpret_cast<const volatile float*>(NFS_AT(data_008FAE84)),
        *reinterpret_cast<const volatile float*>(NFS_AT(data_009018E0)),
        *reinterpret_cast<const volatile float*>(NFS_AT(data_009018DC)),Vector,Scalar,Surface,Tint};
    Apply(parameters,flags,runtime);
}
void PublishVectorConstants_6c76e0(void* parameters,unsigned flags) {MaterialConstants::Apply(*static_cast<MaterialLightingParameters*>(parameters),flags);}
} // namespace nfs::render
NFS_BIND_CODE(0x006c76e0,nfs::render::PublishVectorConstants_6c76e0);
NFS_DIAGNOSTIC_CODE(0x006c76e0,nfs::render::PublishVectorConstants_6c76e0);
#endif
