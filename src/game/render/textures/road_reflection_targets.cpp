#include "game/render/textures/road_reflection_targets.h"
#include "platform/render.h"
#include "game/render/textures/target_formats.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::render {
constinit RoadReflectionTargetSlots RoadReflectionTargets::slots_{};

namespace {
template<class T> volatile T& Global(unsigned address) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(address);
}

// Only the two words written by LockTexture are described here.
struct LockedTexel {
    int pitch;
    void* pixels;
};
static_assert(sizeof(LockedTexel) == 8);

void* Device() { return Global<void*>(NFS_AT(bss_00982BDC)); }

unsigned ReleaseHeldSlot(void* volatile& slot, void* object) {
    if (object == nullptr) return 0u;
    const unsigned count = ::nfs::platform::render::ReleaseObject(object);
    slot = nullptr;
    return count;
}

unsigned ReleaseSlot(void* volatile& slot) {
    return ReleaseHeldSlot(slot, slot);
}
}  // namespace

struct RoadReflectionTargets::Extent {
    unsigned width;
    unsigned height;
};

void RoadReflectionTargets::InitializeFallbackTexel() {
    void* const texture = LiveSlots().primaryTexture;
    LockedTexel locked;
    if (::nfs::platform::render::MapTexture(texture, 0u, &locked, ::nfs::platform::render::MapAccess::Write) != 0)
        return;
    Global<unsigned>(reinterpret_cast<unsigned>(locked.pixels)) = 0xffffffffu;
    // LockTexture can change the published texture; Unlock uses the fresh slot.
    void* const current = LiveSlots().primaryTexture;
    ::nfs::platform::render::UnlockTexture(current, 0u);
}

long RoadReflectionTargets::CreatePrimaryTexture(void* device,
        const Extent& extent, platform::render::gpu::Format format, bool enabled) {
    const long result = ::nfs::platform::render::CreateImage(device, {{static_cast<unsigned>(extent.width), static_cast<unsigned>(extent.height)}, format, static_cast<unsigned>(1u), 1, 1, (enabled ? 1u : 0u) != 0}, &Slots().primaryTexture);
    if (!enabled && result == 0) InitializeFallbackTexel();
    // Lock/Unlock results never replace the primary CreateTexture result.
    return result;
}

bool RoadReflectionTargets::CreatePrimarySurfaces(const Extent& extent) {
    void* const texture = LiveSlots().primaryTexture;
    if (::nfs::platform::render::GetTextureSurface(
            texture, 0u, &Slots().primarySurface) != 0)
        return false;
    const auto depthFormat = TargetFormats().sceneDepth;
    void* const device = Device();
    return ::nfs::platform::render::CreateSurface(device, {{extent.width, extent.height}, depthFormat, 1, 1, 1, true}, &Slots().depthSurface) == 0;
}

bool RoadReflectionTargets::CreateSecondaryTargets(const Extent& extent) {
    // Both switches are fresh after the depth callback, with short-circuiting.
    if (Global<unsigned>(NFS_AT(data_0090185C)) != 3u ||
        Global<unsigned>(NFS_AT(data_009017D4)) == 0u)
        return true;
    const auto format = TargetFormats().scene;
    void* const device = Device();
    if (::nfs::platform::render::CreateImage(device, {{static_cast<unsigned>(extent.width), static_cast<unsigned>(extent.height)}, format, static_cast<unsigned>(1u), 1, 1, true}, &Slots().secondaryTexture) != 0)
        return false;
    void* const texture = LiveSlots().secondaryTexture;
    return ::nfs::platform::render::GetTextureSurface(
        texture, 0u, &Slots().secondarySurface) == 0;
}

unsigned RoadReflectionTargets::DisableAndRelease() {
    // Native captures this first object before disabling either switch. Every
    // later slot is read only after the preceding release/clear has completed.
    void* const primary = LiveSlots().primaryTexture;
    Global<unsigned>(NFS_AT(data_009017D4)) = 0u;
    Global<unsigned>(NFS_AT(data_0090185C)) = 0u;
    ReleaseHeldSlot(LiveSlots().primaryTexture, primary);
    ReleaseSlot(LiveSlots().primarySurface);
    ReleaseSlot(LiveSlots().depthSurface);
    ReleaseSlot(LiveSlots().secondaryTexture);
    return ReleaseSlot(LiveSlots().secondarySurface);
}

unsigned RoadReflectionTargets::Create() {
    const bool enabled = Global<unsigned>(NFS_AT(data_009017D4)) != 0u;
    const auto format = TargetFormats().scene;
    void* const device = Device();
    const Extent extent = enabled ? Extent{0x140u, 0xf0u} : Extent{1u, 1u};
    if (CreatePrimaryTexture(device, extent, format, enabled) != 0 ||
        !CreatePrimarySurfaces(extent) || !CreateSecondaryTargets(extent))
        return DisableAndRelease();
    return 0u;
}

// cdecl0, bare return; preserve the native EAX outcome rather than a made-up HR.
unsigned CreateReflectionTargets_6bcdc0() {
    return RoadReflectionTargets::Create();
}
}  // namespace nfs::render

NFS_BIND_CODE(0x006bcdc0, nfs::render::CreateReflectionTargets_6bcdc0);
NFS_DIAGNOSTIC_CODE(0x006bcdc0, nfs::render::CreateReflectionTargets_6bcdc0);
