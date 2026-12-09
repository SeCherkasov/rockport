#if defined(__i386__)
#include "game/render/lighting/directional_lights.h"
#include "game/render/lighting/lighting_legacy_publication.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "platform/render.h"
#include "platform/render/materials.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"
namespace nfs::render {
namespace {
template<class T> volatile T& Global(unsigned address) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(address);
}
LightShaderState& Shader(void*) {return *Global<LightShaderState*>(NFS_AT(bss_00982C80));}
void Matrix(void*,platform::render::Material* material,void* handle,const unsigned* value) {
    platform::render::MaterialSetMatrix(material,static_cast<platform::render::MaterialParameter*>(handle),value);
}
void Light(void*,unsigned index,const platform::render::SceneLight& value) {
    platform::render::SetSceneLight(Global<void*>(NFS_AT(bss_00982BDC)),index,value);
}
void Enable(void*,unsigned index,bool value) {
    platform::render::EnableSceneLight(Global<void*>(NFS_AT(bss_00982BDC)),index,value);
}
}
DirectionalLightRuntime LegacyDirectionalLightRuntime() {
    return {nullptr,lighting_legacy::Sky,Shader,NFS_OBJ(data_008FAE78),NFS_OBJ(data_008FAE7C,.field_00),NFS_OBJ(sharedGeometryEpsilon),Matrix,Light,Enable};
}
int DirectionalLights::Build(LightContext* context,LightRig& rig,const float* position,const void* extra,const void* view,void* object) {
    if(context==nullptr) return -1;
    const void* basis=view;
    if(object!=nullptr) {
        const auto* owner=static_cast<const unsigned char*>(object);
        const void* selected=*reinterpret_cast<const void* const volatile*>(owner+0x40);
        if(selected!=nullptr) basis=selected;
    }
    auto runtime=LegacyDirectionalLightRuntime();return Build(context,rig,position,extra,basis,runtime);
}
void DirectionalLights::Apply(LightContext* context,const void* view) {
    auto runtime=LegacyDirectionalLightRuntime();Apply(context,view,runtime);
}
int SetupLights_502130(void* context,void* lights,const float* position,const void* extra,const void* view,void* object) {
    if(context==nullptr) return -1;
    return DirectionalLights::Build(static_cast<LightContext*>(context),*static_cast<LightRig*>(lights),position,extra,view,object);
}
void SetLights_6c7420(void* context,const void* view) {DirectionalLights::Apply(static_cast<LightContext*>(context),view);}
}
NFS_BIND_CODE(0x00502130,nfs::render::SetupLights_502130);
NFS_DIAGNOSTIC_CODE(0x00502130,nfs::render::SetupLights_502130);
NFS_BIND_CODE(0x006c7420,nfs::render::SetLights_6c7420);
NFS_DIAGNOSTIC_CODE(0x006c7420,nfs::render::SetLights_6c7420);
#endif
