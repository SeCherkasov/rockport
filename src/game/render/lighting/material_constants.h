#pragma once

#include <cstddef>

namespace nfs::platform::render {struct SurfaceLighting;}

namespace nfs::render {

// The accessed prefix of the streamed lighting parameters, not allocation size.
struct __attribute__((may_alias)) MaterialLightingParameters {
    unsigned char unknown00[0x30];
    float volatile diffuseMinimumIntensity;
    float volatile diffuseMinimumColour[3];
    float volatile diffuseRangeIntensity;
    float volatile diffuseRangeColour[3];
    unsigned volatile diffuseAlphaWord;
    float volatile diffuseAlphaEnd;
    float volatile specularPower;
    float volatile specularMinimumIntensity;
    float volatile specularMinimumColour[3];
    float volatile specularRangeIntensity;
    float volatile specularRangeColour[3];
    float volatile environmentPower;
    float volatile environmentMinimumIntensity;
    float volatile environmentMinimumColour[3];
    float volatile environmentRangeIntensity;
    float volatile environmentRangeColour[3];
};
static_assert(offsetof(MaterialLightingParameters, diffuseMinimumIntensity) == 0x30);
static_assert(offsetof(MaterialLightingParameters, diffuseMinimumColour) == 0x34);
static_assert(offsetof(MaterialLightingParameters, diffuseRangeIntensity) == 0x40);
static_assert(offsetof(MaterialLightingParameters, diffuseRangeColour) == 0x44);
static_assert(offsetof(MaterialLightingParameters, diffuseAlphaWord) == 0x50);
static_assert(offsetof(MaterialLightingParameters, diffuseAlphaEnd) == 0x54);
static_assert(offsetof(MaterialLightingParameters, specularPower) == 0x58);
static_assert(offsetof(MaterialLightingParameters, specularMinimumIntensity) == 0x5c);
static_assert(offsetof(MaterialLightingParameters, specularMinimumColour) == 0x60);
static_assert(offsetof(MaterialLightingParameters, specularRangeIntensity) == 0x6c);
static_assert(offsetof(MaterialLightingParameters, specularRangeColour) == 0x70);
static_assert(offsetof(MaterialLightingParameters, environmentPower) == 0x7c);
static_assert(offsetof(MaterialLightingParameters, environmentMinimumIntensity) == 0x80);
static_assert(offsetof(MaterialLightingParameters, environmentMinimumColour) == 0x84);
static_assert(offsetof(MaterialLightingParameters, environmentRangeIntensity) == 0x90);
static_assert(offsetof(MaterialLightingParameters, environmentRangeColour) == 0x94);
static_assert(sizeof(MaterialLightingParameters) == 0xa0);

enum class MaterialLightingParameter : unsigned {
    DiffuseMinimum=14, DiffuseRange=15,
    EnvironmentRange=21, EnvironmentMinimum=22, EnvironmentPower=23,
    SpecularMinimum=81, SpecularPower=82, SpecularRange=83,
};
struct MaterialLightingShader {
    const volatile int& format;
    const volatile unsigned char& usesShaderProgram;
};
// Required live renderer queries and publications. Parameter handles and owner
// pointers are resolved by the provider on every publication.
struct MaterialLightingRuntime {
    void* context;
    MaterialLightingShader (*shader)(void*);
    bool (*xboxProfile)(void*);
    const volatile float* (*skyIntensity)(void*);
    bool (*diffuseOverride)(void*);
    const volatile float& spanScale;
    const volatile float& specularPowerScale;
    const volatile float& environmentPowerScale;
    void (*vector)(void*,MaterialLightingParameter,const float*);
    void (*scalar)(void*,MaterialLightingParameter,float);
    void (*surface)(void*,const platform::render::SurfaceLighting&);
    void (*tint)(void*,unsigned);
};
class MaterialConstants {
public:
#if defined(__i386__)
    static void Apply(const MaterialLightingParameters& parameters,unsigned flags);
#endif
    // Parameters have already passed through the caller's profile asset resolver.
    static void Apply(const MaterialLightingParameters& parameters,unsigned flags,
                      MaterialLightingRuntime& runtime);
};
} // namespace nfs::render
