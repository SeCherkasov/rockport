#pragma once
#include "core/config.h"

namespace nfs::render::xbox360 {
// Inputs belong to one original draw, before any transient texture aliasing.
// Texture slot identity selects the car normal-map path; record pointer identity
// is used only to reject the actual missing/default normal texture.
struct GeometryShaderInputs {
    GraphicsProfile profile = GraphicsProfile::PC;
    unsigned baselineFormat = 0;
    const void* diffuseRecord = nullptr;
    const void* normalRecord = nullptr;
    const void* defaultRecord = nullptr;
    const void* grassComparisonRecord = nullptr; // Actual texture-table record selected by mesh byte1b.
    unsigned solidKey = 0;
    unsigned meshShaderIndex = 0;
    unsigned char diffuseSlot = 0;
    unsigned char normalSlot = 0;
    unsigned diffuseKey = 0;
    unsigned diffuseEffectKey = 0;
    unsigned char solidState = 0;
    int viewMode = 0;
    bool grassEnabled = false;
};

// Pure source assignment rule from ASI eViewPlatInterface_Render_Hook.
// Returns an owner format, without changing a mesh, texture, or declaration.
// Formats24/25/26/28 require the prepared exclusive profile bank. Format5 is
// the existing glass owner; format23 is the source car-shadow reflection owner.
// No Debug27 route
// is invented merely because its authored owner exists.
struct GeometryShaderSelection {
    unsigned ownerFormat;
    bool writesMeshShaderIndex;
    unsigned meshShaderIndex;
    bool glassAssignment;
    bool writesMaterial;
};
GeometryShaderSelection SelectXbox360GeometryShaderState(const GeometryShaderInputs& inputs);
unsigned SelectXbox360GeometryShader(const GeometryShaderInputs& inputs);
} // namespace nfs::render::xbox360
