#include "game/render/geometry/render_pools.h"
#include "game/render/passes/effect_draw_queue.h"
#include "game/memory/pools/slotpool_manager.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <array>
#include <cstddef>

namespace nfs::render {
namespace {
using memory::SlotPool;
using memory::SlotPoolManager;

template<class T> volatile T& Global(unsigned address) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(address);
}
template<class T> volatile T& At(void* base, unsigned offset) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(static_cast<unsigned char*>(base) + offset);
}
volatile unsigned& Flags(SlotPool* pool) {
    return At<unsigned>(pool, offsetof(SlotPool, objects) + offsetof(memory::ObjPool, flags));
}
SlotPool* CreatePool(unsigned stride, unsigned count, unsigned name) {
    return SlotPoolManager::Current().Create(stride, count, name, 0);
}
SlotPool* OpenEmitterPool(unsigned cell, unsigned stride, unsigned count, unsigned name) {
    SlotPool* const pool = CreatePool(stride, count, name);
    Global<SlotPool*>(cell) = pool;
    Flags(pool) &= ~1u;
    SlotPool* const published = Global<SlotPool*>(cell);
    Flags(published) &= ~2u;
    return published;
}
std::array<unsigned, 3> EmitterPoolAddresses() {
    return {NFS_AT(bss_00916060), kEmitterPool.Address(), kEmitterGroupPool.Address()};
}
}

void RenderPools::OpenDrawPools() {
    SlotPool* const textures = CreatePool(4, 256, NFS_AT(rdata_008AE924));
    Global<SlotPool*>(NFS_AT(bss_00982ADC)) = textures;
    Flags(textures) &= ~2u;
    SlotPool* const meshes = CreatePool(0x44, 4096, NFS_AT(rdata_008B0040));
    Global<SlotPool*>(NFS_AT(bss_00982C90)) = meshes;
    Flags(meshes) &= ~2u;
    EffectDrawQueue::PrepareStorage();
}

memory::SlotPool* RenderPools::OpenEmitterPools() {
    OpenEmitterPool(NFS_AT(bss_00916060), 0x70, 1024, NFS_AT(rdata_00899D94));
    OpenEmitterPool(::nfs::render::kEmitterPool.Address(), 0x90, 500, NFS_AT(rdata_00899DA8));
    return OpenEmitterPool(::nfs::render::kEmitterGroupPool.Address(), 0x80, 200, NFS_AT(rdata_00899DB8));
}

void RenderPools::RetainEmitterPages() {
    const auto cells = EmitterPoolAddresses();
    for (unsigned cell : cells) {
        Flags(Global<SlotPool*>(cell)) |= 1u;
    }
    for (unsigned cell : cells) {
        Flags(Global<SlotPool*>(cell)) &= ~4u;
    }
}

void RenderPools::ReclaimEmitterPages() {
    const auto cells = EmitterPoolAddresses();
    for (unsigned cell : cells) {
        Flags(Global<SlotPool*>(cell)) &= ~1u;
    }
    for (unsigned cell : cells) {
        Flags(Global<SlotPool*>(cell)) |= 4u;
    }
    for (unsigned index = cells.size(); index-- != 0;) {
        // A sweep can replace the next pool; re-read its global when reached.
        SlotPool* const pool = Global<SlotPool*>(cells[index]);
        const int total = At<int>(pool, offsetof(SlotPool, totalSlots));
        if (total != At<int>(pool, offsetof(SlotPool, blockSlots))) {
            pool->ReclaimExpandedBlocks();
        }
    }
}

void OpenRenderPools_6e42b0() { RenderPools::OpenDrawPools(); }
}  // namespace nfs::render

namespace nfs::sweep07 {
void CollapseFXSlotPools() { render::RenderPools::ReclaimEmitterPages(); }
}

NFS_BIND_CODE(0x006e42b0, nfs::render::OpenRenderPools_6e42b0);
NFS_DIAGNOSTIC_CODE(0x006e42b0, nfs::render::OpenRenderPools_6e42b0);
NFS_BIND_CODE(0x004ff0a0, nfs::render::RenderPools::OpenEmitterPools);
NFS_DIAGNOSTIC_CODE(0x004ff0a0, nfs::render::RenderPools::OpenEmitterPools);
NFS_BIND_CODE(0x004fe4a0, nfs::sweep07::CollapseFXSlotPools);
NFS_DIAGNOSTIC_CODE(0x004fe4a0, nfs::sweep07::CollapseFXSlotPools);
