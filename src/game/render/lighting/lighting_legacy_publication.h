#pragma once
#if defined(__i386__)
#include "game/render/lighting/lighting_publication.h"
#include "game/render/lighting/sky_lighting_state.h"
#include "platform/render/materials.h"
namespace nfs::render::lighting_legacy {
inline const volatile float* Sky(void*) {return reinterpret_cast<const volatile float*>(ReadVolatileSkyLightingState());}
inline void Vector(void*,platform::render::Material* material,void* handle,const float* value) {
    platform::render::MaterialSetVector(material,static_cast<platform::render::MaterialParameter*>(handle),value);
}
inline void Integer(void*,platform::render::Material* material,void* handle,unsigned value) {
    platform::render::MaterialSetInt(material,static_cast<platform::render::MaterialParameter*>(handle),value);
}
inline LightingPublication Services() {return {nullptr,Sky,Vector,Integer};}
} // namespace nfs::render::lighting_legacy
#endif
