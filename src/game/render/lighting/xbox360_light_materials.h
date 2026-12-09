#pragma once

#include "game/render/lighting/material_constants.h"
#include <cstddef>

namespace nfs::render::xbox360 {

// ModData/LightMaterials gMpB records contain a terminated name followed by
// 30 floats, corresponding to streamed eLightMaterial offsets 0x30..0xa8.
struct LightMaterialCopy {
    MaterialLightingParameters parameters;
    float metallicScale;
    float specularHotSpot;
};
static_assert(offsetof(LightMaterialCopy, parameters) == 0);
static_assert(offsetof(LightMaterialCopy, metallicScale) == 0xa0);
static_assert(offsetof(LightMaterialCopy, specularHotSpot) == 0xa4);
static_assert(sizeof(LightMaterialCopy) == 0xa8);

bool PrepareLightMaterials(const char* path);
bool LightMaterialsReady();
// The caller owns the transient copy for the whole Apply invocation. Unmapped
// records retain their original identity and values; no streamed data changes.
const MaterialLightingParameters& ResolveLightMaterial(
    const MaterialLightingParameters& original, LightMaterialCopy& copy);

} // namespace nfs::render::xbox360
