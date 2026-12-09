#pragma once
#include <cstddef>

namespace nfs::attrib {
// Attribute resolution includes profile overrides and the existing default
// block. These callbacks only borrow storage; all blending remains here.
struct EnvironmentAttributes {
    void* context;
    const float* (*block)(void*, const void*, unsigned);
    const float* (*value)(void*, const void*, unsigned, unsigned);
};
void BlendSkyStates(void* result, float amount, const void* from, const void* to,
                    const EnvironmentAttributes& attributes);
struct BlendedSkyState {
    alignas(16) float result[40];
    const void* sources[8];
    float key;
    float weight;
    float held;
};
// The owner selects the two source sets. The optional override remains a
// borrowed cell: it is read again for publication after the comparison.
void PublishBlendedSkyState(BlendedSkyState& state, float key,
                           const volatile float& overrideKey,
                           bool visualTreatment,
                           const EnvironmentAttributes& attributes);

struct FogOverride {
    float low[4], high[4];
    float lowScale, highScale;
    unsigned phaseTail;
    float phase;
    unsigned byValue;
};
struct FogConstants {
    float low[4], high[4];
    unsigned char enabled;
    // Fourth components of the derived blocks are not written by 6D6CF0.
    float sums[4], reciprocals[4], scaledLow[4], scaledHigh[4], phase[4];
};
struct FogConstantServices {
    EnvironmentAttributes attributes;
    void* (*open)(void*, unsigned key);
    void (*release)(void*, void*);
    void (*publishBlock)(void*, unsigned idOffset, const float*);
    void (*publishWord)(void*, unsigned idOffset, unsigned);
};
void PublishFogConstants(FogConstants& output, const FogOverride* overrideValues,
                         float minimum, float maximum, const float* fixedBlock,
                         const FogConstantServices& services);
struct FlareParameterServices {
    void* context;
    bool (*databaseAvailable)(void*);
    void* (*open)(void*, unsigned key);
    const std::byte* (*profileRecord)(void*, void*, unsigned profile);
    void (*release)(void*, void*);
};
void UpdateLightFlareParameters(unsigned profile, const FlareParameterServices& services);
} // namespace nfs::attrib
