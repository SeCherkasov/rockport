#include "game/world/original_data/scenery_effect_slots.h"
#include "game/render/geometry/render_pools.h"
#include "game/file/archives/archive_resource_storage.h"
#include "game/car/original_data/car_resource_slots.h"
#include "game/world/original_data/world_object_slots.h"
#include "game/memory/pools/objpool.h"

#include <bit>

#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "game/file/original_data/objects.h"
#include "game/frontend/original_data/objects.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"
#include "game/world/roads/path_finder_publication.h"
#include "game/world/streaming/car_loader_pools.h"

namespace nfs::memory {
namespace {
template <unsigned Identity>
unsigned PublishedPoolAddress() {
    if constexpr (Identity == 0x004faa90u) return ::nfs::render::kTexturePackPool.Address();
    else if constexpr (Identity == 0x004fac00u) return ::nfs::render::kTexturePackPool.Address();
    else if constexpr (Identity == 0x004fb100u) return ::nfs::file::kStreamingPackPool.Address();
    else if constexpr (Identity == 0x004fdaa0u) return NFS_AT(bss_00916060);
    else if constexpr (Identity == 0x004fdbb0u) return ::nfs::render::kEmitterPool.Address();
    else if constexpr (Identity == 0x004fdd40u) return ::nfs::render::kEmitterGroupPool.Address();
    else if constexpr (Identity == 0x005681e0u) return NFS_AT(bss_0091CF9C);
    else if constexpr (Identity == 0x0064a420u) return NFS_AT(bss_00925878);
    else if constexpr (Identity == 0x0064cbb0u) return NFS_AT(bss_00925900);
    else if constexpr (Identity == 0x0064cdd0u) return NFS_AT(bss_00925900);
    else if constexpr (Identity == 0x0064d040u) return NFS_AT(bss_00925914);
    else if constexpr (Identity == 0x0064d0a0u) return NFS_AT(bss_00925914);
    else if constexpr (Identity == 0x0064d180u) return NFS_AT(bss_0092591C);
    else if constexpr (Identity == 0x0064d550u) return NFS_AT(bss_00925914);
    else if constexpr (Identity == 0x006fede0u) return NFS_AT(bss_00911F58);
    else if constexpr (Identity == 0x00721e70u) return NFS_AT(bss_009A3A00);
    else if constexpr (Identity == 0x00721f40u) return NFS_AT(skidSetPool);
    else if constexpr (Identity == 0x00725680u) return NFS_AT(bss_009A3AC4);
    else if constexpr (Identity == 0x007256b0u) return NFS_AT(bss_009A3AC8);
    else if constexpr (Identity == 0x007369a0u) return NFS_AT(bss_009B09B8);
    else if constexpr (Identity == 0x00736bb0u) return NFS_AT(vehicleDamagePartPool);
    else if constexpr (Identity == 0x00736c90u) return NFS_AT(vehicleDamageZonePoolStorage);
    else if constexpr (Identity == 0x00737400u) return NFS_AT(carEffectPositionPoolStorage);
    else if constexpr (Identity == 0x0073a200u) return world::kCarTexturePackPool.Address();
    else if constexpr (Identity == 0x0073a230u) return world::kCarSolidPackPool.Address();
    else if constexpr (Identity == 0x0073a260u) return world::kCarSkinLayerPool.Address();
    else if constexpr (Identity == 0x0073a320u) return world::kCarRideInfoPool.Address();
    else if constexpr (Identity == 0x00764e00u) return world::kPathFinderNodePool.Address();
    else if constexpr (Identity == 0x00764ee0u) return world::kPathFinderSearchPool.Address();
    else static_assert(Identity != Identity, "Unknown published object pool");
}
template <unsigned Identity>
ObjPool* ReleasePublished(void* block) {
    ObjPool* const pool =
        *reinterpret_cast<ObjPool* volatile*>(PublishedPoolAddress<Identity>());
    return pool->ReleaseObject(block);
}
}  // namespace

// The incoming block is captured before borrowing its published pool. The
// release returns that held receiver, including when the write aliases the slot.
template <unsigned Identity>
ObjPool* ObjPool::ReleasePublishedStorage(void* block) {
    return ReleasePublished<Identity>(block);
}

template <unsigned Identity>
int ObjPool::ReleasePublishedCallback(void* block) {
    return std::bit_cast<int>(reinterpret_cast<unsigned>(ReleasePublished<Identity>(block)));
}

}  // namespace nfs::memory

NFS_BIND_CODE(0x004faa90, nfs::memory::ObjPool::ReleasePublishedStorage<0x004faa90u>);
NFS_DIAGNOSTIC_CODE(0x004faa90, nfs::memory::ObjPool::ReleasePublishedStorage<0x004faa90u>);
NFS_BIND_CODE(0x004fac00, nfs::memory::ObjPool::ReleasePublishedStorage<0x004fac00u>);
NFS_DIAGNOSTIC_CODE(0x004fac00, nfs::memory::ObjPool::ReleasePublishedStorage<0x004fac00u>);
NFS_BIND_CODE(0x004fb100, nfs::memory::ObjPool::ReleasePublishedStorage<0x004fb100u>);
NFS_DIAGNOSTIC_CODE(0x004fb100, nfs::memory::ObjPool::ReleasePublishedStorage<0x004fb100u>);
NFS_BIND_CODE(0x004fdaa0, nfs::memory::ObjPool::ReleasePublishedStorage<0x004fdaa0u>);
NFS_DIAGNOSTIC_CODE(0x004fdaa0, nfs::memory::ObjPool::ReleasePublishedStorage<0x004fdaa0u>);
NFS_BIND_CODE(0x004fdbb0, nfs::memory::ObjPool::ReleasePublishedStorage<0x004fdbb0u>);
NFS_DIAGNOSTIC_CODE(0x004fdbb0, nfs::memory::ObjPool::ReleasePublishedStorage<0x004fdbb0u>);
NFS_BIND_CODE(0x004fdd40, nfs::memory::ObjPool::ReleasePublishedStorage<0x004fdd40u>);
NFS_DIAGNOSTIC_CODE(0x004fdd40, nfs::memory::ObjPool::ReleasePublishedStorage<0x004fdd40u>);
NFS_BIND_CODE(0x005681e0, nfs::memory::ObjPool::ReleasePublishedStorage<0x005681e0u>);
NFS_DIAGNOSTIC_CODE(0x005681e0, nfs::memory::ObjPool::ReleasePublishedStorage<0x005681e0u>);
NFS_BIND_CODE(0x0064a420, nfs::memory::ObjPool::ReleasePublishedStorage<0x0064a420u>);
NFS_DIAGNOSTIC_CODE(0x0064a420, nfs::memory::ObjPool::ReleasePublishedStorage<0x0064a420u>);
NFS_BIND_CODE(0x0064cbb0, nfs::memory::ObjPool::ReleasePublishedStorage<0x0064cbb0u>);
NFS_DIAGNOSTIC_CODE(0x0064cbb0, nfs::memory::ObjPool::ReleasePublishedStorage<0x0064cbb0u>);
NFS_BIND_CODE(0x0064cdd0, nfs::memory::ObjPool::ReleasePublishedStorage<0x0064cdd0u>);
NFS_DIAGNOSTIC_CODE(0x0064cdd0, nfs::memory::ObjPool::ReleasePublishedStorage<0x0064cdd0u>);
NFS_BIND_CODE(0x0064d040, nfs::memory::ObjPool::ReleasePublishedStorage<0x0064d040u>);
NFS_DIAGNOSTIC_CODE(0x0064d040, nfs::memory::ObjPool::ReleasePublishedStorage<0x0064d040u>);
NFS_BIND_CODE(0x0064d0a0, nfs::memory::ObjPool::ReleasePublishedStorage<0x0064d0a0u>);
NFS_DIAGNOSTIC_CODE(0x0064d0a0, nfs::memory::ObjPool::ReleasePublishedStorage<0x0064d0a0u>);
NFS_BIND_CODE(0x0064d180, nfs::memory::ObjPool::ReleasePublishedStorage<0x0064d180u>);
NFS_DIAGNOSTIC_CODE(0x0064d180, nfs::memory::ObjPool::ReleasePublishedStorage<0x0064d180u>);
NFS_BIND_CODE(0x0064d550, nfs::memory::ObjPool::ReleasePublishedStorage<0x0064d550u>);
NFS_DIAGNOSTIC_CODE(0x0064d550, nfs::memory::ObjPool::ReleasePublishedStorage<0x0064d550u>);
NFS_BIND_CODE(0x006fede0, nfs::memory::ObjPool::ReleasePublishedCallback<0x006fede0u>);
NFS_DIAGNOSTIC_CODE(0x006fede0, nfs::memory::ObjPool::ReleasePublishedCallback<0x006fede0u>);
NFS_BIND_CODE(0x00721e70, nfs::memory::ObjPool::ReleasePublishedStorage<0x00721e70u>);
NFS_DIAGNOSTIC_CODE(0x00721e70, nfs::memory::ObjPool::ReleasePublishedStorage<0x00721e70u>);
NFS_BIND_CODE(0x00721f40, nfs::memory::ObjPool::ReleasePublishedStorage<0x00721f40u>);
NFS_DIAGNOSTIC_CODE(0x00721f40, nfs::memory::ObjPool::ReleasePublishedStorage<0x00721f40u>);
NFS_BIND_CODE(0x00725680, nfs::memory::ObjPool::ReleasePublishedStorage<0x00725680u>);
NFS_DIAGNOSTIC_CODE(0x00725680, nfs::memory::ObjPool::ReleasePublishedStorage<0x00725680u>);
NFS_BIND_CODE(0x007256b0, nfs::memory::ObjPool::ReleasePublishedStorage<0x007256b0u>);
NFS_DIAGNOSTIC_CODE(0x007256b0, nfs::memory::ObjPool::ReleasePublishedStorage<0x007256b0u>);
NFS_BIND_CODE(0x007369a0, nfs::memory::ObjPool::ReleasePublishedStorage<0x007369a0u>);
NFS_DIAGNOSTIC_CODE(0x007369a0, nfs::memory::ObjPool::ReleasePublishedStorage<0x007369a0u>);
NFS_BIND_CODE(0x00736bb0, nfs::memory::ObjPool::ReleasePublishedStorage<0x00736bb0u>);
NFS_DIAGNOSTIC_CODE(0x00736bb0, nfs::memory::ObjPool::ReleasePublishedStorage<0x00736bb0u>);
NFS_BIND_CODE(0x00736c90, nfs::memory::ObjPool::ReleasePublishedStorage<0x00736c90u>);
NFS_DIAGNOSTIC_CODE(0x00736c90, nfs::memory::ObjPool::ReleasePublishedStorage<0x00736c90u>);
NFS_BIND_CODE(0x00737400, nfs::memory::ObjPool::ReleasePublishedStorage<0x00737400u>);
NFS_DIAGNOSTIC_CODE(0x00737400, nfs::memory::ObjPool::ReleasePublishedStorage<0x00737400u>);
NFS_BIND_CODE(0x0073a200, nfs::memory::ObjPool::ReleasePublishedStorage<0x0073a200u>);
NFS_DIAGNOSTIC_CODE(0x0073a200, nfs::memory::ObjPool::ReleasePublishedStorage<0x0073a200u>);
NFS_BIND_CODE(0x0073a230, nfs::memory::ObjPool::ReleasePublishedStorage<0x0073a230u>);
NFS_DIAGNOSTIC_CODE(0x0073a230, nfs::memory::ObjPool::ReleasePublishedStorage<0x0073a230u>);
NFS_BIND_CODE(0x0073a260, nfs::memory::ObjPool::ReleasePublishedStorage<0x0073a260u>);
NFS_DIAGNOSTIC_CODE(0x0073a260, nfs::memory::ObjPool::ReleasePublishedStorage<0x0073a260u>);
NFS_BIND_CODE(0x0073a320, nfs::memory::ObjPool::ReleasePublishedStorage<0x0073a320u>);
NFS_DIAGNOSTIC_CODE(0x0073a320, nfs::memory::ObjPool::ReleasePublishedStorage<0x0073a320u>);
NFS_BIND_CODE(0x00764e00, nfs::memory::ObjPool::ReleasePublishedStorage<0x00764e00u>);
NFS_DIAGNOSTIC_CODE(0x00764e00, nfs::memory::ObjPool::ReleasePublishedStorage<0x00764e00u>);
NFS_BIND_CODE(0x00764ee0, nfs::memory::ObjPool::ReleasePublishedStorage<0x00764ee0u>);
NFS_DIAGNOSTIC_CODE(0x00764ee0, nfs::memory::ObjPool::ReleasePublishedStorage<0x00764ee0u>);
