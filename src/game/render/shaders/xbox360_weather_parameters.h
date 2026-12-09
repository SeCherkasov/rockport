#pragma once

namespace nfs::platform::render {
struct Material;
}

namespace nfs::render::xbox360_weather_parameters {

enum Issue : unsigned {
    MissingLocalCenter = 1u << 0,
    MissingBaseAlphaRef = 1u << 1,
    MissingDistortionBackground = 1u << 2,
    MissingMiscMap1 = 1u << 3,
    MissingRainIntensity = 1u << 4,
    MissingSurfaceReflection = 1u << 5,
    ParameterWriteFailed = 1u << 6,
};

// Live draw publishers report missing inputs and parameter write failures.
unsigned PublishLocalCenter(platform::render::Material& material,
                            const float value[4]);
unsigned PublishDistortionBackground(platform::render::Material& material,
                                     void* texture);
// ASI DrawShadows road inputs: Primary().unknown68 (Rain), words+0x36a0/+0x28c.
unsigned PublishRoadWeather(platform::render::Material& material);
bool RoadWeatherReady();
// Named car reflection mask, distinct from the onscreen rain background.
unsigned PublishReflectionMask(platform::render::Material& material);
bool ReflectionMaskReady();
// Discard observations from the previous active session only after rollback.
// Calling this on an active Xbox device preserves all current errors.
void ResetInactiveObservations(void* device);
// Candidate-level source blockers plus errors observed by live rain callbacks.
// The preparation/commit coordinator should consult this for Xbox candidates.
unsigned UnresolvedParameterMask(void* device = nullptr);

}  // namespace nfs::render::xbox360_weather_parameters
