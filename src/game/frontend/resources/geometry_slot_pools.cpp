#include "game/frontend/resources/geometry_slot_pools.h"
#include "game/memory/pools/slotpool_manager.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::memory {
void* OpenNamedPool_4662e0(unsigned, unsigned, const char*, unsigned);
void* NFS_THISCALL Malloc_465f70(void*);
}
namespace nfs::frontend {
void* NFS_THISCALL Advance_45f2c0(void*);
namespace {
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
}
memory::SlotPool* GeometrySlotPools::RenderObjects() {
    return Global<memory::SlotPool*>(NFS_AT(bss_0091CF9C));
}
memory::SlotPool* GeometrySlotPools::Polygons() {
    return Global<memory::SlotPool*>(NFS_AT(bss_0091CFA0));
}
memory::SlotPool* GeometrySlotPools::PolygonSpare() {
    return Global<memory::SlotPool*>(NFS_AT(bss_0091CFA4));
}
memory::SlotPool* GeometrySlotPools::Open(unsigned stride, unsigned count, const char* name) {
    return static_cast<memory::SlotPool*>(memory::OpenNamedPool_4662e0(stride, count, name, 0));
}
memory::SlotPool* GeometrySlotPools::CreatePrimary() {
    memory::SlotPool* const objects = Open(0x70, 0x180,
        reinterpret_cast<const char*>(NFS_AT(rdata_008A0770)));
    Global<memory::SlotPool*>(NFS_AT(bss_0091CF9C)) = objects;
    memory::SlotPool* const polygons = Open(0xc0, 0x348,
        reinterpret_cast<const char*>(NFS_AT(rdata_008A0758)));
    Global<memory::SlotPool*>(NFS_AT(bss_0091CFA0)) = polygons;
    return polygons;
}
void* GeometrySlotPools::DestroyPrimary() {
    ::nfs::memory::SlotPoolManager::DestroyCurrent(RenderObjects());
    memory::SlotPool* const polygons = Polygons();
    Global<memory::SlotPool*>(NFS_AT(bss_0091CF9C)) = nullptr;
    // The native primary polygon handle remains published after destruction.
    return reinterpret_cast<void*>(::nfs::memory::SlotPoolManager::DestroyCurrentNative(polygons));
}
void GeometrySlotPools::CreatePolygonSpare() {
    memory::SlotPool* const spare = Open(0xc0, 0x200,
        reinterpret_cast<const char*>(NFS_AT(rdata_008A0788)));
    Global<memory::SlotPool*>(NFS_AT(bss_0091CFA4)) = spare;
    // Publication precedes the flags read. This is not a replacement handle
    // read: Open's held return receives the flag change, including on failure.
    auto* const fields = static_cast<volatile memory::SlotPool*>(spare);
    const unsigned flags = fields->objects.flags;
    fields->objects.flags = flags & ~4u;
}
void* GeometrySlotPools::AllocatePolygon() {
    memory::SlotPool* const primary = Polygons();
    auto* const fields = static_cast<volatile memory::SlotPool*>(primary);
    int used = fields->objects.count;
    // Consume the count before the capacity load (native 56F9C6 -> 56F9C9).
    asm volatile("" : "+r"(used) : : "memory");
    const int capacity = fields->totalSlots;
    if (used != capacity) return Advance_45f2c0(primary);
    if (PolygonSpare() == nullptr) CreatePolygonSpare();
    // Reload after Open/publication/flag update, matching the native tail.
    return memory::Malloc_465f70(PolygonSpare());
}
void* GeometrySlotPools::AllocateRenderObject() {
    return RenderObjects()->Allocate();
}
}  // namespace nfs::frontend
