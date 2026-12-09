#include "game/render/lighting/xbox360_shadow.h"
#include "game/render/lighting/shadow_targets.h"
#include "game/render/shaders/shader_types.h"
#include "game/render/passes/effect_draw_queue.h"
#include "platform/render/native.h"
#include "platform/render/materials.h"
#include "platform/render.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <atomic>
#include <cstring>
#include <initializer_list>

namespace nfs::render::xbox360_shadow {
namespace {
namespace graphics = platform::render;
std::atomic<bool> depthPass{};
void* completedTexture = nullptr;
void* Device() { return *reinterpret_cast<void* const*>(NFS_AT(bss_00982BDC)); }
bool Xbox() { return graphics::native::ActiveGraphicsProfile(Device()) == GraphicsProfile::Xbox360; }
template<class T> T Read(const void* pointer, unsigned offset) {
    T value;
    std::memcpy(&value, static_cast<const unsigned char*>(pointer) + offset, sizeof(value));
    return value;
}
void* Texture(const void* record) {
    if (!record) return nullptr;
    const void* storage = Read<const void*>(record, 0);
    return storage ? Read<void*>(storage, 0x18) : nullptr;
}
}

void PrepareDepthTarget() {
    if (!Xbox()) return;
    // Flush before publishing the new phase. Previous draws may still sample
    // this image: detach them before RenderTargetSelector installs its target.
    EffectDrawQueue::SortAndFlush();
    for (unsigned unit = 0; unit < 16; ++unit)
        graphics::SetFragmentTexture(Device(), unit, nullptr);
    completedTexture = nullptr;
}
void BeginDepthPass() {
    if (Xbox() && *reinterpret_cast<const int*>(NFS_AT(bss_00982C08)) != 0)
        depthPass.store(true, std::memory_order_release);
}
void EndDepthPass(bool completed) {
    if (!depthPass.exchange(false, std::memory_order_acq_rel)) return;
    completedTexture = completed ? ShadowTargets::LiveSlots().depthTexture : nullptr;
}
void InvalidateMap() { completedTexture = nullptr; }
bool DepthPassActive() { return depthPass.load(std::memory_order_acquire); }


unsigned Xbox360ShadowReadiness() {
    if (*reinterpret_cast<const int*>(NFS_AT(data_00901830))<=0) {
        completedTexture=nullptr;
        return 0;
    }
    void* const texture = ShadowTargets::LiveSlots().depthTexture;
    if (!texture) return 1;
    graphics::ImageInfo info{};
    return graphics::GetTextureInfo(texture, 0, &info) >= 0 &&
        info.format == graphics::gpu::Format::Depth24Stencil8 &&
        info.size.width == ShadowTargets::Width() &&
        info.size.height == ShadowTargets::Height() ? 0u : 1u;
}

unsigned PublishXbox360ShadowParameters(ShaderBase& shader, const void* diffuse) {
    auto* const material = shader.material;
    if (!material) return 4;
    unsigned issues = 0;
    const bool writing = DepthPassActive();
    void* const depth = ShadowTargets::LiveSlots().depthTexture;
    const bool shadowsEnabled=*reinterpret_cast<const int*>(NFS_AT(data_00901830))>0;
    if (!shadowsEnabled) completedTexture=nullptr;
    const bool enabled=shadowsEnabled && !writing && depth && completedTexture==depth;
    using Handles = graphics::MaterialShadowParameters;
    using Slot = graphics::MaterialParameter* Handles::*;
    const auto lookup = [&](Slot slot) {
        const auto* handles = graphics::MaterialShadowParameterHandles(material);
        return handles ? handles->*slot : nullptr;
    };
    auto integer = [&](Slot slot, unsigned value) {
        if (auto* parameter = lookup(slot))
            if (graphics::MaterialSetInt(material, parameter, value) < 0) issues |= 4;
    };
    auto word = [&](Slot slot, unsigned value) {
        if (auto* parameter = lookup(slot))
            if (graphics::MaterialSetFloatWords(material, parameter, value) < 0) issues |= 4;
    };
    auto scalar = [&](Slot slot, float value) {
        if (auto* parameter = lookup(slot))
            if (graphics::MaterialSetFloat(material, parameter, value) < 0) issues |= 4;
    };
    // ASI 10032514 and 10035cdf: phase-specific -0 and -0.01.
    word(&Handles::bias, writing ? 0x80000000u : 0xbc23d70au);
    integer(&Handles::enabled, enabled);
    const unsigned width = ShadowTargets::Width(), height = ShadowTargets::Height();
    if (!width || !height) issues |= 1;
    else {
        scalar(&Handles::scaleX, 1.0f / width);
        scalar(&Handles::scaleY, 1.0f / height);
    }
    for (const auto slot : {&Handles::shadowMap, &Handles::grassShadowTexture})
        if (auto* parameter = lookup(slot))
            if (graphics::MaterialSetTexture(material, parameter, writing ? nullptr : depth) < 0)
                issues |= 4;
    // ASI 10031817..27 reads the original diffuse record, byte 55 != 2.
    // The alpha-texture pass must see the same record as its ordinary draw.
    if (lookup(&Handles::alphaEnabled)) {
        if (!diffuse) issues |= 2;
        else integer(&Handles::alphaEnabled, Read<unsigned char>(diffuse, 0x55) != 2);
    }
    word(&Handles::alphaMin, 0x3f000000u); // ASI 100324e8 / 10035cbc.
    const bool diffuseWidth=lookup(&Handles::diffuseWidth);
    const bool diffuseHeight=lookup(&Handles::diffuseHeight);
    if (writing && diffuseWidth!=diffuseHeight) issues|=4;
    if (writing && diffuseWidth && diffuseHeight) {
        void* const texture = Texture(diffuse);
        graphics::ImageInfo info{};
        if (!texture || graphics::GetTextureInfo(texture, 0, &info) < 0) issues |= 2;
        else {
            scalar(&Handles::diffuseWidth, static_cast<float>(info.size.width));
            scalar(&Handles::diffuseHeight, static_cast<float>(info.size.height));
            for (const auto slot: {&Handles::diffuseMap, &Handles::grassDiffuseTexture})
                if (auto* parameter=lookup(slot))
                    if (graphics::MaterialSetTexture(material,parameter,texture)<0) issues|=4;
        }
    }
    return issues;
}
}  // namespace nfs::render::xbox360_shadow
