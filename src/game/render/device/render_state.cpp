#include "platform/render/materials.h"
#include "game/render/device/render_state.h"
#include "game/render/device/render_pass_publication.h"
#include "game/render/device/resources.h"
#include "game/render/shaders/shader_registry.h"
#include "core/hook.h"
#include "core/original.h"
#include "platform/render.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::render {
constinit void* RenderState::vertexBuffer_{};
constinit unsigned RenderState::indexBuffer_{};
constinit ShaderBindingCache RenderState::bindingCache_{};
constinit unsigned RenderState::bindingFlags_{};

namespace {
template<class T> volatile T& At(void* base, unsigned offset) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(static_cast<unsigned char*>(base) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    return At<T>(reinterpret_cast<void*>(address), 0);
}
void* Device() { return Global<void*>(NFS_AT(bss_00982BDC)); }
unsigned Filter(bool minification) {
    const unsigned level = Global<unsigned>(NFS_AT(data_00901818));
    if (static_cast<int>(level) <= 1 || level != 2) return static_cast<unsigned>(platform::render::gpu::Filter::Linear);
    if (!(minification ? DeviceResources::VolatileCapabilities().minAnisotropy : DeviceResources::VolatileCapabilities().magAnisotropy)) return static_cast<unsigned>(platform::render::gpu::Filter::Linear);
    return 1u + (DeviceResources::VolatileAdapterIdentity().vendorId != 0x102bu);
}
}  // namespace

// 0x006C00B0: callbacks may replace the device between stages.
void RenderState::ClearTextures() {
    for (unsigned stage = 0; stage < 8; ++stage)
        platform::render::SetFragmentTexture(Device(), stage, nullptr);
}

int RenderState::FilteringLevel() {
    return Global<unsigned>(NFS_AT(data_00901818)) != 0 ? 2 : 1;
}

unsigned RenderState::ResetBindingCache() {
    auto& cache = BindingCache();
    cache.primaryPass = nullptr;
    cache.secondInput = nullptr;
    cache.thirdInput = nullptr;
    cache.fourthInput = nullptr;
    cache.fifthInput = nullptr;
    return 0;
}

// 0x006CFCE0: preserve callback order and fresh per-stage settings/bounds.
int RenderState::ApplyDefaults() {
    using Property = platform::render::gpu::PipelineProperty;
    struct Setting { Property property; unsigned value; };
    static constexpr Setting settings[] = {
        {Property::DepthTest, 1}, {Property::DepthWrite, 1},
        {Property::DepthCompare, static_cast<unsigned>(platform::render::gpu::Compare::LessEqual)},
        {Property::AlphaCompare, static_cast<unsigned>(platform::render::gpu::Compare::Greater)},
        {Property::FogEnabled, 0},
    };
    for (const auto& setting : settings)
        platform::render::SetPipelineProperty(Device(), setting.property, setting.value);
    platform::render::SetSceneLighting(Device(), false, true, true);
    void* const colourDevice = Device();
    LiveRenderPass().tintMode = 2;
    ::nfs::platform::render::SetPipelineProperty(colourDevice, ::nfs::platform::render::gpu::PipelineProperty::ColourMask, 0x0f);

    for (unsigned stage = 0; stage < DeviceResources::VolatileCapabilities().textureUnits; ++stage) {
        const unsigned minFilter = Filter(true);
        platform::render::SetSamplerProperty(Device(), stage, platform::render::gpu::SamplerProperty::MinFilter, minFilter);
        const unsigned magFilter = Filter(false);
        platform::render::SetSamplerProperty(Device(), stage, platform::render::gpu::SamplerProperty::MagFilter, magFilter);
        const unsigned mipFilter = FilteringLevel();
        ::nfs::platform::render::SetSamplerProperty(Device(), stage, ::nfs::platform::render::gpu::SamplerProperty::MipFilter, mipFilter);
        const bool anisotropic = Global<unsigned>(NFS_AT(data_00901818)) == 2;
        void* const device = Device();
        const unsigned maximum = anisotropic ? DeviceResources::VolatileCapabilities().maxAnisotropy : 1;
        ::nfs::platform::render::SetSamplerProperty(device, stage, ::nfs::platform::render::gpu::SamplerProperty::Anisotropy, maximum);
    }

    const bool multisampling = Global<unsigned>(NFS_AT(data_008F921C)) != 0 &&
        Global<int>(NFS_AT(data_00901808)) > 0;
    ::nfs::platform::render::SetPipelineProperty(Device(), ::nfs::platform::render::gpu::PipelineProperty::Multisample, multisampling ? 1 : 0);
    for (unsigned stage = 0; stage < DeviceResources::VolatileCapabilities().textureUnits; ++stage) {
        platform::render::ResetSurfaceSampling(Device(), stage);
    }
    void* const renderer = ShaderRegistry::ReadVolatile(0);
    void* const effect = At<void*>(renderer, 0x48);
    void* const shader = At<void*>(renderer, 0x44);
    void* const handle = At<void*>(shader, 0x18c);
    platform::render::MaterialSetInt(static_cast<::nfs::platform::render::Material*>(effect),static_cast<::nfs::platform::render::MaterialParameter*>(handle), 7);
    return ResetBindingCache();
}

void ClearTextureStages_6c00b0() { RenderState::ClearTextures(); }
int FilteringLevel_6c1500() { return RenderState::FilteringLevel(); }
unsigned ClearFiveGlobals_6c6880() { return RenderState::ResetBindingCache(); }
int SetDefaultRenderStates_6cfce0() { return RenderState::ApplyDefaults(); }

}  // namespace nfs::render

NFS_BIND_CODE(0x006c00b0, nfs::render::ClearTextureStages_6c00b0);
NFS_DIAGNOSTIC_CODE(0x006c00b0, nfs::render::ClearTextureStages_6c00b0);
NFS_BIND_CODE(0x006c1500, nfs::render::FilteringLevel_6c1500);
NFS_DIAGNOSTIC_CODE(0x006c1500, nfs::render::FilteringLevel_6c1500);
NFS_BIND_CODE(0x006c6880, nfs::render::ClearFiveGlobals_6c6880);
NFS_DIAGNOSTIC_CODE(0x006c6880, nfs::render::ClearFiveGlobals_6c6880);
NFS_BIND_CODE(0x006cfce0, nfs::render::SetDefaultRenderStates_6cfce0);
NFS_DIAGNOSTIC_CODE(0x006cfce0, nfs::render::SetDefaultRenderStates_6cfce0);
