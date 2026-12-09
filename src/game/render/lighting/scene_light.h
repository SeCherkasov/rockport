#pragma once

#include "game/render/lighting/light_context.h"
#include "game/render/lighting/lighting_publication.h"

namespace nfs::render {
void PublishAmbientLight(LightShaderState&,const volatile float&,LightingPublication&);

class SceneLight final {
public:
#if defined(__i386__)
    static void Apply(LightShaderState& shader);
#endif
    static void Apply(LightShaderState& shader,LightingPublication& publication);
};

}  // namespace nfs::render
