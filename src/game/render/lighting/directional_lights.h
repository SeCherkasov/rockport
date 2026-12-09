#pragma once

#include "game/render/lighting/light_context.h"
#include "platform/render/scene_inputs.h"

namespace nfs::render {

struct DirectionalLightRuntime {
    void* context;
    const volatile float* (*sky)(void*);
    LightShaderState& (*shader)(void*);
    const volatile float& diffuseScale;
    const volatile float& specularScale;
    const volatile float& epsilon;
    void (*matrix)(void*,platform::render::Material*,void*,const unsigned*);
    void (*light)(void*,unsigned,const platform::render::SceneLight&);
    void (*enable)(void*,unsigned,bool);
};
#if defined(__i386__)
DirectionalLightRuntime LegacyDirectionalLightRuntime();
#endif

class DirectionalLights final {
public:
#if defined(__i386__)
    static int Build(LightContext* context, LightRig& rig, const float* position,
                     const void* extra, const void* view, void* object);
    static void Apply(LightContext* context, const void* view);
#endif
    static int Build(LightContext* context,LightRig& rig,const float* position,
                     const void* extra,const void* basis,DirectionalLightRuntime& runtime);
    static int Build(LightContext*,LightRig&,const float*,const void*,const void*,
                     DirectionalLightRuntime&,const float* skyDirection);
    static void Apply(LightContext* context,const void* view,DirectionalLightRuntime& runtime);
};

}  // namespace nfs::render
