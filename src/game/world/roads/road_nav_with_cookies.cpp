#include "core/hook.h"
#include "game/world/original_data/low_rdata.h"
#include "game/memory/legacy/memory.h"
#include "game/world/roads/road_nav_with_cookies.h"

#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"

namespace nfs::world {
namespace {
struct Lifetime {
    WRoadNavWithCookies* owner;
    volatile bool baseReady;
};
void ReleaseBase(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    if (lifetime.baseReady) {
        lifetime.baseReady = false;
        lifetime.owner->nav.Destroy();
    }
}
void Construct(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    auto& owner = *lifetime.owner;
    owner.nav.Initialize();
    static_cast<volatile WRoadNav*>(&owner.nav)->field_0 =
        reinterpret_cast<void*>(NFS_AT(roadNavWithCookiesTable));
    lifetime.baseReady = true;
    owner.trail.ring.Initialize(32);
    owner.nav.AttachCookieTrail(&owner.trail.ring);
    lifetime.baseReady = false;
}
void Detach(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    auto& owner = *lifetime.owner;
    static_cast<volatile WRoadNav*>(&owner.nav)->field_0 =
        reinterpret_cast<void*>(NFS_AT(roadNavWithCookiesTable));
    lifetime.baseReady = true;
    owner.nav.AttachCookieTrail(nullptr);
}
}

// 0x00410700: the completed base owns cleanup if attaching unwinds.
WRoadNavWithCookies* WRoadNavWithCookies::Initialize() {
    Lifetime lifetime{this, false};
    platform::RunWithRuntimeCleanup(Construct, ReleaseBase, &lifetime);
    return this;
}

// 0x004047b0: detach embedded storage before the base can free its trail.
void WRoadNavWithCookies::Destroy() {
    Lifetime lifetime{this, false};
    platform::RunWithRuntimeCleanup(Detach, ReleaseBase, &lifetime);
}

}  // namespace nfs::world

namespace nfs::world {
WRoadNavWithCookies* NFS_THISCALL WRoadNavWithCookies::Delete(WRoadNavWithCookies* self, unsigned flags) {
    self->Destroy();
    if ((flags & 1) != 0 && self != nullptr) {
        memory::FastMemFree(memory::kFastMem, self, 0xaf8, nullptr);
    }
    return self;
}
}  // namespace nfs::world

NFS_BIND_CODE(0x00404810, nfs::world::WRoadNavWithCookies::Delete);
NFS_DIAGNOSTIC_CODE(0x00404810, nfs::world::WRoadNavWithCookies::Delete);
