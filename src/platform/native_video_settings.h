#pragma once
#include <span>

namespace nfs::platform::render {
struct DeviceFeatures;
namespace gpu { struct SamplerDesc; }
}
namespace nfs::platform {
struct NativeScreenResolution {
    unsigned width=0,height=0;
    bool operator==(const NativeScreenResolution&) const = default;
};
// Enumerated on the window's actual monitor; duplicate refresh rates collapse.
void RefreshNativeScreenResolutions(void* window);
std::span<const NativeScreenResolution> NativeScreenResolutions();
enum class NativeVideoDetail {WorldLod,CarLod,ShadowDetail,RoadReflection,CarReflection,
                             CarReflectionUpdate,Rain,OverBright};
unsigned ReadNativeVideoDetail(NativeVideoDetail detail);
unsigned ReadNativePerformanceLevel();
// Independent imported motion gate and the stock hidden display detail.
bool ReadNativeMotionBlurEnabled();
unsigned ReadNativeDepthOfFieldDetail();
// ReadRegistrySettings_006C1C00: existing g_FSAALevel, not a new config value.
unsigned ReadNativeAntiAliasingQuality();
// Native Window publishes the actual adapter's colour/depth intersection.
void SetNativeAntiAliasingSupport(unsigned samples);
unsigned NativeAntiAliasingSupport();
unsigned NativeAntiAliasingMaximum();
// ConfigureDisplayMode_006BFAB0 quality indexing over supported sample counts.
unsigned NativeAntiAliasingSamples(unsigned quality, unsigned supported, bool normalizeVulkan=true);
// ReadRegistrySettings_006C1C00 / DisplaySettings+68 (g_TextureFiltering).
unsigned ReadNativeTextureFilteringLevel();
// ASI 100359C2 publishes this bias to each Xbox material with MIPMAPBIAS.
constexpr float NativeXboxMipMapBias(unsigned filtering) {return filtering==2?-.25f:-1.5f;}
// ReadRegistrySettings_006C1C00: VTMode, defaulting to zero.
bool ReadNativeVisualTreatmentEnabled();
unsigned ReadNativeVisualTreatmentMode();
// ShaderResources::ApplyDefaults / RenderState::ApplyDefaults. The sampler's
// address, colour and LOD fields are not part of this filtering selection.
render::gpu::SamplerDesc NativeTextureFiltering(unsigned level,
    const render::DeviceFeatures&,unsigned vendorId);
}
