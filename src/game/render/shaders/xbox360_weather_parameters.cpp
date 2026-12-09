#include "game/render/shaders/xbox360_weather_parameters.h"

#include "game/render/lighting/xbox360_environment.h"
#include "platform/render/materials.h"
#include "platform/render/native.h"
#include "game/render/postprocess/xbox360_rain.h"
#include "game/render/scene/scene_view.h"
#include <cstring>
#include "game/render/textures/profile_textures.h"
#include "game/string/string.h"

#include <atomic>

namespace nfs::render { void* GetTextureInfo_503400(unsigned, int, int); }

namespace nfs::render::xbox360_weather_parameters {
namespace {

std::atomic<unsigned> dynamicIssues{0};
std::atomic<unsigned> writeFailures{0};

void SetBits(std::atomic<unsigned>& destination, unsigned mask, unsigned bits) {
    unsigned current = destination.load(std::memory_order_relaxed);
    unsigned desired;
    do {
        desired = (current & ~mask) | (bits & mask);
    } while (!destination.compare_exchange_weak(
        current, desired, std::memory_order_relaxed));
}

void* NativeTexture(const void* record) {
    if (!record) return nullptr;
    const void* platform;
    std::memcpy(&platform,record,sizeof(platform));
    if (!platform) return nullptr;
    void* texture;
    std::memcpy(&texture,static_cast<const unsigned char*>(platform)+0x18,sizeof(texture));
    return texture;
}

void* ReflectionMask(bool prepared = false) {
    // ASI 0x1003427f..ab binds named RVM_MASK to gCarShader+0xc4,
    // absolute handle0x1005cc4c. Never substitute diffuse/opacity/rain textures.
    const unsigned key = str::Hash("RVM_MASK");
    void* record = GetTextureInfo_503400(key,0,0);
    if (prepared) record = ResolvePreparedProfileTexture(key,record);
    else if (ProfileTexturesActive()) record = ResolveProfileTexture(key,record);
    return NativeTexture(record);
}

bool IsXbox360() {
    return xbox360_environment::ActiveGraphicsProfile() == GraphicsProfile::Xbox360;
}

}  // namespace

unsigned PublishLocalCenter(platform::render::Material& material,
                            const float value[4]) {
    if (!IsXbox360()) return 0;

    auto* const parameter = platform::render::FindMaterialParameter(
        &material, "LocalCenter");
    unsigned issue = parameter == nullptr ? MissingLocalCenter : 0u;
    if (parameter != nullptr &&
        platform::render::MaterialSetVector(&material, parameter, value) < 0)
        issue |= ParameterWriteFailed;
    SetBits(dynamicIssues, MissingLocalCenter, issue);
    SetBits(writeFailures, 1u, issue & ParameterWriteFailed ? 1u : 0u);
    return issue;
}

unsigned PublishDistortionBackground(platform::render::Material& material,
                                     void* texture) {
    if (!IsXbox360()) return 0;

    unsigned issue = texture == nullptr ? MissingDistortionBackground : 0u;
    auto* const parameter = texture != nullptr
        ? platform::render::FindMaterialParameter(&material, "DistortionBackground")
        : nullptr;
    if (texture != nullptr && parameter == nullptr)
        issue |= MissingDistortionBackground;
    else if (parameter != nullptr &&
             platform::render::MaterialSetTexture(&material, parameter, texture) < 0)
        issue |= ParameterWriteFailed;
    SetBits(dynamicIssues, MissingDistortionBackground, issue);
    SetBits(writeFailures, 2u, issue & ParameterWriteFailed ? 2u : 0u);
    return issue;
}

bool ReflectionMaskReady() { return ReflectionMask(true) != nullptr; }

unsigned PublishReflectionMask(platform::render::Material& material) {
    if (!IsXbox360()) return 0;
    auto* parameter = platform::render::FindMaterialParameter(&material,"MiscMap1Texture");
    if (!parameter) return 0;
    void* texture = ReflectionMask();
    unsigned issue = texture ? 0u : MissingMiscMap1;
    if (texture && platform::render::MaterialSetTexture(&material,parameter,texture) < 0)
        issue |= ParameterWriteFailed;
    SetBits(dynamicIssues,MissingMiscMap1,issue);
    SetBits(writeFailures,8u,issue & ParameterWriteFailed ? 8u : 0u);
    return issue;
}

bool RoadWeatherReady() { return SceneViewRegistry::Primary().unknown68 != nullptr; }

unsigned PublishRoadWeather(platform::render::Material& material) {
    if (!IsXbox360()) return 0;
    unsigned issues = 0;
    const void* rain = SceneViewRegistry::Primary().unknown68;
    // ASI 0x10053fa8 stores original SceneViewRegistry base0x009195e0.
    // Its +0xd8 is Primary().unknown68, not a second weather singleton.
    // Absolute gWorldReflectShader handles: +ac=1005ed64, +b0=1005ed68.
    for (unsigned field = 0; field != 2; ++field) {
        const char* name = field == 0 ? "SurfaceReflection" : "RainIntensity";
        auto* parameter = platform::render::FindMaterialParameter(&material,name);
        if (!parameter) continue;
        const unsigned missing = field == 0 ? MissingSurfaceReflection : MissingRainIntensity;
        if (!rain) { issues |= missing; continue; }
        unsigned word;
        // ASI 0x10035f6e..82 / 0x10035fbf..fd3: bit-preserving SetFloat.
        std::memcpy(&word,static_cast<const unsigned char*>(rain)+(field == 0 ? 0x36a0 : 0x28c),4);
        if (platform::render::MaterialSetFloatWords(&material,parameter,word) < 0)
            issues |= ParameterWriteFailed;
    }
    SetBits(dynamicIssues,MissingSurfaceReflection|MissingRainIntensity,issues);
    SetBits(writeFailures,4u,issues & ParameterWriteFailed ? 4u : 0u);
    return issues;
}

void ResetInactiveObservations(void* device) {
    if (!device || platform::render::native::ActiveGraphicsProfile(device) == GraphicsProfile::Xbox360)
        return;
    dynamicIssues.store(0,std::memory_order_relaxed);
    writeFailures.store(0,std::memory_order_relaxed);
}

unsigned UnresolvedParameterMask(void* device) {
    // The coordinator uses this while preparing an Xbox candidate, before the
    // renderer has committed that profile. Keep the source blockers visible
    // independently of the currently active device profile.
    const auto* rain = xbox360::GetRainOwner(device);
    return (rain && rain->Ready() ? 0u : MissingBaseAlphaRef) | (ReflectionMaskReady() ? 0u : MissingMiscMap1) |
           (RoadWeatherReady() ? 0u : MissingRainIntensity | MissingSurfaceReflection) |
           dynamicIssues.load(std::memory_order_relaxed) |
           (writeFailures.load(std::memory_order_relaxed) != 0
                ? ParameterWriteFailed
                : 0u);
}

}  // namespace nfs::render::xbox360_weather_parameters
