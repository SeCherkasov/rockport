#include "game/memory/runtime_memory.h"
#include "game/memory/legacy/memory.h"
#include "core/hook.h"
#include "game/world/roads/wroadnav.h"
#include "game/world/roads/path_finder_publication.h"

#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::sweep04 { void NFS_THISCALL RemoveByKey_76d320(void*, unsigned); }
namespace nfs::attrib { void NFS_THISCALL WRoadNav_DetermineVehicleHalfWidth(void*); }

namespace nfs::world {
namespace {
template <class T>
T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
using RawWord = unsigned __attribute__((may_alias));
void ClearTriple(float* destination) {
    auto* const words = reinterpret_cast<volatile RawWord*>(destination);
    words[0] = 0;
    words[1] = 0;
    words[2] = 0;
}
}

struct WRoadNav::Lifetime {
    WRoadNav* nav;
    volatile int stage;
};

void WRoadNav::ReleaseSpline(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    const int index = lifetime.stage;
    lifetime.stage = index - 1;
    lifetime.nav->splines[index].Destroy();
}

void WRoadNav::UnwindSplines(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    if (lifetime.stage >= 0) {
        // The remaining scopes survive an exception in this release as well.
        platform::RunWithRuntimeCleanup(ReleaseSpline, UnwindSplines, payload);
    }
}

void WRoadNav::ConstructMembers(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    WRoadNav* const nav = lifetime.nav;
    auto& storage = *static_cast<volatile WRoadNav*>(nav);
    storage.field_0 = reinterpret_cast<void*>(NFS_AT(rdata_008B5C18, 0x8));
    nav->splines[0].Initialize();
    lifetime.stage = 0;
    nav->splines[1].Initialize();
    lifetime.stage = 1;
    nav->splines[2].Initialize();
    lifetime.stage = 2;
    storage.vehicle = nullptr;
    storage.field_51 = 0;
    storage.field_52 = 0;
    storage.field_53 = 0;
    storage.field_54 = 0;
    storage.cookieTrail = nullptr;
    storage.trailEnabled = 0;
    storage.pathSegments = nullptr;
    storage.occlusion[0] = nullptr;
    storage.occlusion[1] = nullptr;
    storage.field_60 = 0;
    storage.unk_64 = 0;
    nav->Reset();
    lifetime.stage = -1;
}

WRoadNav* WRoadNav::Initialize() {
    Lifetime lifetime{this, -1};
    platform::RunWithRuntimeCleanup(ConstructMembers, UnwindSplines, &lifetime);
    return this;
}

void WRoadNav::DestroyMembers(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    WRoadNav* const nav = lifetime.nav;
    auto& storage = *static_cast<volatile WRoadNav*>(nav);
    storage.field_0 = reinterpret_cast<void*>(NFS_AT(rdata_008B5C18, 0x8));
    auto* const registry = kPublishedPathFinder.Ref();
    lifetime.stage = 2;
    if (registry != nullptr) {
        sweep04::RemoveByKey_76d320(registry, reinterpret_cast<unsigned>(nav));
    }
    if (void* const trail = storage.cookieTrail; trail != nullptr) {
        ::nfs::memory::runtime::Release(trail);
    }
    if (const unsigned short* const segments = storage.pathSegments; segments != nullptr) {
        ::nfs::memory::runtime::Release(const_cast<unsigned short*>(segments));
    }
    ReleaseSpline(payload);
    ReleaseSpline(payload);
    ReleaseSpline(payload);
}

void WRoadNav::Destroy() {
    Lifetime lifetime{this, -1};
    platform::RunWithRuntimeCleanup(DestroyMembers, UnwindSplines, &lifetime);
}

void WRoadNav::Reset() {
    auto& storage = *static_cast<volatile WRoadNav*>(this);
    CookieTrail* const attached = storage.cookieTrail;
    storage.field_50 = 0;
    if (attached != nullptr) {
        attached->Clear();
    }
    storage.field_4 = 0;
    attrib::WRoadNav_DetermineVehicleHalfWidth(this);
    ClearTriple(position);
    ClearTriple(&field_bc);
    ClearTriple(&field_d4);
    ClearTriple(&field_c8);
    ClearTriple(unk_ec);
    ClearTriple(unk_e0);
    storage.navigationMode = 0;
    storage.field_7c = 1;
    storage.laneType = 0;
    storage.field_2e0 = 0;
    storage.unk_2d8 = 0;
    storage.field_2da = 0xffff;
    storage.segmentEnd = 0;
    storage.segmentIndex = 0;
    storage.segmentProgress = 0.0f;
    storage.field_94 = 0;
    storage.field_2c0 = 0;
    storage.field_2c1 = 0;
    storage.pad_2c2[0] = 0;
    storage.field_2c3 = 0;
    storage.laneOffset = 0.0f;
    storage.laneStart = 0.0f;
    storage.laneTarget = 0.0f;
    storage.laneChangeDuration = 0.0f;
    storage.laneChangeElapsed = 0.0f;
    storage.field_4c = 0.0f;
}

}  // namespace nfs::world

namespace nfs::sweep13 { void NFS_THISCALL Destructor_76e220(void*); }

namespace nfs::world {
// 0x00774200: native4; flags remain by value across destruction.
__attribute__((force_align_arg_pointer))
void* NFS_THISCALL WRoadNav::Delete(void* storage, unsigned flags) {
    ::nfs::sweep13::Destructor_76e220(storage);
    if ((flags & 1) != 0 && storage != nullptr) {
        memory::FastMemFree(memory::kFastMem, storage, 0x2e8, nullptr);
    }
    return storage;
}
} // namespace nfs::world

NFS_BIND_CODE(0x00774200, nfs::world::WRoadNav::Delete);
NFS_DIAGNOSTIC_CODE(0x00774200, nfs::world::WRoadNav::Delete);
