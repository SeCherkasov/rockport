#include "game/render/lighting/xbox360_shadow.h"
#include "game/render/textures/render_targets.h"
#include "game/render/lighting/shadow_targets.h"
#include "game/render/portsettings.h"
#include "platform/render.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::render {

constinit ShadowTargetSlots ShadowTargets::slots_{};

namespace {
template<class T> volatile T& Global(unsigned address) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(address);
}
}

unsigned ShadowTargets::activeWidth = 0;
unsigned ShadowTargets::activeHeight = 0;

struct ShadowTargets::Resources {
    void* colour = nullptr;
    void* depth = nullptr;
    void* colourSurface = nullptr;
    void* depthSurface = nullptr;
};

unsigned ShadowTargets::Width() {
    return activeWidth ? activeWidth : portsettings::RequestedShadowWidth();
}
unsigned ShadowTargets::Height() {
    return activeHeight ? activeHeight : portsettings::RequestedShadowHeight();
}

bool ShadowTargets::Allocate(Resources& resources, void* device,
                             unsigned width, unsigned height) {
    using namespace ::nfs::platform::render;
    return CreateImage(device, {{static_cast<unsigned>(width), static_cast<unsigned>(height)}, ::nfs::platform::render::gpu::Format::BGRA8, static_cast<unsigned>(1), 1, 1, true}, &resources.colour) >= 0 && resources.colour &&
           CreateImage(device, {{static_cast<unsigned>(width), static_cast<unsigned>(height)}, ::nfs::platform::render::gpu::Format::Depth24Stencil8, static_cast<unsigned>(1), 1, 1, true}, &resources.depth) >= 0 && resources.depth &&
           GetTextureSurface(resources.colour, 0, &resources.colourSurface) >= 0 &&
                         resources.colourSurface &&
           GetTextureSurface(resources.depth, 0, &resources.depthSurface) >= 0 &&
                         resources.depthSurface;
}

void ShadowTargets::Release(Resources& resources) {
    void* const objects[] = {resources.colourSurface, resources.depthSurface,
                             resources.colour, resources.depth};
    for (void* object : objects)
        if (object != nullptr) ::nfs::platform::render::ReleaseObject(object);
}

void ShadowTargets::Publish(const Resources& resources) {
    xbox360_shadow::InvalidateMap();
    auto& slots = LiveSlots();
    const auto replace = [](void* volatile& slot, void* replacement) {
        void* const previous = slot;
        slot = replacement;
        if (previous != nullptr) ::nfs::platform::render::ReleaseObject(previous);
    };
    replace(slots.colourSurface, resources.colourSurface);
    replace(slots.depthSurface, resources.depthSurface);
    replace(slots.colourTexture, resources.colour);
    replace(slots.depthTexture, resources.depth);
}

int ShadowTargets::Create() {
    void* const device = Global<void*>(NFS_AT(bss_00982BDC));
    const unsigned width = portsettings::RequestedShadowWidth();
    const unsigned height = portsettings::RequestedShadowHeight();
    Resources resources;
    if (!Allocate(resources, device, width, height)) {
        Release(resources);
        return static_cast<int>(0x80004005u);
    }
    Publish(resources);
    Global<unsigned>(NFS_AT(bss_00982C08)) = 1u;
    activeWidth = width;
    activeHeight = height;
    return 0;
}

void ShadowTargets::Refresh() {
    if (LiveSlots().colourTexture == nullptr) return;
    if (activeWidth == portsettings::RequestedShadowWidth() &&
        activeHeight == portsettings::RequestedShadowHeight()) return;
    if (Create() == 0) RenderTargets::RebuildBindings();
}

// 0x006C8850: release each current reference without clearing any slot.
void ShadowTargets::ReleaseReferences() {
    xbox360_shadow::InvalidateMap();
    auto& slots = LiveSlots();
    const auto release = [](void* object) {
        if (object != nullptr) ::nfs::platform::render::ReleaseObject(object);
    };
    release(slots.colourTexture);
    release(slots.depthTexture);
    release(slots.colourSurface);
    release(slots.depthSurface);
}

// Tail of 0x006BD620: each non-null slot is cleared after its callback.
void ShadowTargets::ReleaseAndClearReferences() {
    xbox360_shadow::InvalidateMap();
    auto& slots = LiveSlots();
    const auto release = [](void* volatile& slot) {
        void* const object = slot;
        if (object != nullptr) {
            ::nfs::platform::render::ReleaseObject(object);
            slot = nullptr;
        }
    };
    release(slots.colourTexture);
    release(slots.colourSurface);
    release(slots.depthTexture);
    release(slots.depthSurface);
}

int CreateShadowTargets_6c8770() { return ShadowTargets::Create(); }
}  // namespace nfs::render

NFS_BIND_CODE(0x006c8770, nfs::render::CreateShadowTargets_6c8770);
NFS_DIAGNOSTIC_CODE(0x006c8770, nfs::render::CreateShadowTargets_6c8770);

NFS_BIND_CODE(0x006c86b0, nfs::render::ShadowTargets::Width);
NFS_DIAGNOSTIC_CODE(0x006c86b0, nfs::render::ShadowTargets::Width);
NFS_BIND_CODE(0x006c86c0, nfs::render::ShadowTargets::Height);
NFS_DIAGNOSTIC_CODE(0x006c86c0, nfs::render::ShadowTargets::Height);

NFS_BIND_CODE(0x006c8850, nfs::render::ShadowTargets::ReleaseReferences);
NFS_DIAGNOSTIC_CODE(0x006c8850, nfs::render::ShadowTargets::ReleaseReferences);
