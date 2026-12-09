#pragma once
#include "game/render/lighting/directional_lights.h"
namespace nfs::render {
// CarViewRenderer74E437 gathers lights before submitting the car's meshes.
// Own this cache for one model instance, view and rig only; it must never
// survive a pose, view, sky or profile change.
struct NativeVehicleInstanceLights {
    LightContext local{},fixed{};
    bool localReady=false,fixedReady=false;
    const LightContext& Get(bool worldSpace,LightRig& rig,const float* position,
                            const float* world,const float* view,
                            DirectionalLightRuntime& runtime,const float* sun) {
        auto& context=worldSpace?fixed:local;
        auto& ready=worldSpace?fixedReady:localReady;
        if(!ready) {
            DirectionalLights::Build(&context,rig,position,worldSpace?nullptr:world,view,runtime,sun);
            ready=true;
        }
        return context;
    }
};
}
