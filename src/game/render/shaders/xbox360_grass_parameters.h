#pragma once

#include <array>

namespace nfs::platform::render { struct Material; }

namespace nfs::render::xbox360 {

// The ASI owns one lightmaterials/grassmap record for both grass shaders.
// These values are independent of a mesh's lighting-material prefix.
struct GrassMaterialParameters {
    std::array<float,4> colour;
    float maxShells, height, diffuseSpace, diffuseMipMapBias;
    float noiseSpace, noiseMipMapBias, lowNoiseSpace, lowNoiseIntensity;
    float scruff, curlTightness, lodStart, lodRamp, gamma;
};

// Supplied AlternativeVLT lightmaterials/grassmap, not FX fallback defaults.
bool ReadProvidedGrassMaterialParameters(GrassMaterialParameters&);

enum GrassParameterIssue : unsigned {
    MissingGrassParameter=1u<<0,
    GrassParameterWriteFailed=1u<<1,
};

// Called only for the independent Grass/GrassNormalMap material owners before
// their bank is published. Any missing parameter keeps the bank unprepared.
unsigned PublishGrassMaterialParameters(platform::render::Material*,
                                        const GrassMaterialParameters&);
} // namespace nfs::render::xbox360
