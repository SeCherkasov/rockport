#include "game/world/effects/skid_clan.h"
#include "core/opaque.h"
#include "game/containers/linked_list.h"
#include "game/runtime/exit_registry.h"
#include "game/memory/pools/slotpool_manager.h"
#include "game/memory/pools/objpool.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::memory {
void* OpenNamedPool_4662e0(unsigned size, unsigned count, const char* name, unsigned flags);
}  // namespace nfs::memory
namespace nfs::world {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

containers::RingLinks* LoadedSkidClans() {
    return OpaqueAt<containers::RingLinks>(NFS_AT(bss_009AA480));
}

void NFS_THISCALL DrainSkidClanRing(void* storage) {
    static_cast<containers::RingLinks*>(storage)->DrainPooled(
        &SkidClan::Destroy, OpaqueAt<memory::ObjPool*>(NFS_AT(bss_009A3A00)));
}

void ReleaseLoadedSkidClans() { DrainSkidClanRing(LoadedSkidClans()); }

int InitializeSkidClanRing() {
    containers::RingLinks::InitializeSentinel(LoadedSkidClans());
    return runtime::ExitRegistry::RegisterAtExit(&ReleaseLoadedSkidClans);
}

}  // namespace

// 0x007223D0. The clan-slot pool made once: 0x28 slots of 0x50 bytes under
// the name at 0x008B2A28. The pointer is what stays in eax on both paths.
// The name is EA's, from World/Clans.cpp.
__attribute__((force_align_arg_pointer))
void* SkidClan::InitializePool() {
    if (NFS_OBJ(bss_009A3A00) == nullptr) {
        NFS_OBJ(bss_009A3A00) =
            ::nfs::Named<void*(unsigned, unsigned, const char*, unsigned)>(&::nfs::memory::OpenNamedPool_4662e0)(0x50, 0x28,
                            reinterpret_cast<const char*>(NFS_AT_INT(rdata_008B2A28)), 0);
    }
    return NFS_OBJ(bss_009A3A00);
}

// 0x0072ED40. Empty the circular list whose head is the object at 0x009AA480:
// unlink the node behind the head, destroy it and give it back to the pool at
// 0x009A3A00. The pool pointer is read out of the global on every turn rather
// than once, and that is reproduced: the destructor above it is free to have
// moved it.
__attribute__((force_align_arg_pointer))
void SkidClan::DrainPool() {
    void* const list = LoadedSkidClans();
    for (void* node = At<void*>(list, 0x0); node != list;
         node = At<void*>(list, 0x0)) {
        void* const next = At<void*>(node, 0x0);
        void* const prev = At<void*>(node, 0x4);
        At<void*>(prev, 0x0) = next;
        At<void*>(next, 0x4) = prev;

        SkidClan::Destroy(node);
        memory::ObjPool::ReleaseObjectTo(
            *reinterpret_cast<memory::ObjPool**>(NFS_AT_INT(bss_009A3A00)), node);
    }
}

// 0x0072ED80. Close the pool at 0x009A3A00: drain everything still handed out,
// give the pool itself to the forwarder at 0x00466330 and clear the global. A
// pool that was never opened is left alone.
__attribute__((force_align_arg_pointer))
void SkidClan::ShutdownPool() {
    if (*reinterpret_cast<void**>(NFS_AT_INT(bss_009A3A00)) == nullptr) {
        return;
    }
    SkidClan::DrainPool();
    ::nfs::memory::SlotPoolManager::DestroyCurrent(*reinterpret_cast<void**>(NFS_AT_INT(bss_009A3A00)));
    *reinterpret_cast<void**>(NFS_AT_INT(bss_009A3A00)) = nullptr;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x007223d0, nfs::world::SkidClan::InitializePool);
NFS_DIAGNOSTIC_CODE(0x007223d0, nfs::world::SkidClan::InitializePool);
NFS_BIND_CODE(0x0072ed40, nfs::world::SkidClan::DrainPool);
NFS_DIAGNOSTIC_CODE(0x0072ed40, nfs::world::SkidClan::DrainPool);
NFS_BIND_CODE(0x0072ed80, nfs::world::SkidClan::ShutdownPool);
NFS_DIAGNOSTIC_CODE(0x0072ed80, nfs::world::SkidClan::ShutdownPool);
NFS_BIND_CODE(0x0072ec80, nfs::world::DrainSkidClanRing);
NFS_DIAGNOSTIC_CODE(0x0072ec80, nfs::world::DrainSkidClanRing);
NFS_BIND_CODE(0x00889cc0, nfs::world::InitializeSkidClanRing);
NFS_DIAGNOSTIC_CODE(0x00889cc0, nfs::world::InitializeSkidClanRing);
