#include "game/memory/pools/objpool.h"
#include "game/memory/pools/slotpool_manager.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/location.h"
#include "game/anim/original_data/objects.h"

namespace nfs::shape20 {

// Nothing found is answered false without asking the object anything.
//
// The lookup is a member and reads the container out of ecx: 0x0044a670 starts
// `mov eax,[ecx+4]`. Spelled without `this`, the container arrived as whatever
// our own caller had left in the register.
template <unsigned Target, unsigned Slot>
bool NFS_THISCALL LookupThenVirtual(void* self, void* key) {
    void* const found =
        CodeAt<void* NFS_THISCALL(void*, void*)>(Target)(self, key);
    if (found == nullptr) {
        return false;
    }
    void** const vtable = *reinterpret_cast<void***>(found);
    return reinterpret_cast<bool(NFS_THISCALL*)(void*)>(vtable[Slot / 4])(found);
}

// Back to the pool it came from, and the pool is named by a global rather than
// by the block's own header: `FastMem::Free` counts the free list from the size
// it is given, so a block returned to the wrong pool falls over later and
// elsewhere.
template <auto Pool>
void PoolFreeFrom(void* block) {
    ::nfs::memory::ObjPool::ReleaseObjectTo(
        *reinterpret_cast<::nfs::memory::ObjPool**>(Pool.Address()), block);
}

// A global object is let go, its pointer emptied and a byte beside it cleared.
template <auto Global, auto Flag>
void ReleaseGlobalPair() {
    ::nfs::memory::SlotPoolManager::DestroyCurrent(*reinterpret_cast<void**>(Global.Address()));
    *reinterpret_cast<unsigned*>(Global.Address()) = 0u;
    *reinterpret_cast<unsigned char*>(Flag.Address()) = 0u;
}

}  // namespace nfs::shape20

namespace {

NFS_BIND_CODE(0x0044a7d0, nfs::shape20::LookupThenVirtual<0x44a670u, 0x14u>);
NFS_DIAGNOSTIC_CODE(0x0044a7d0, nfs::shape20::LookupThenVirtual<0x44a670u, 0x14u>);
NFS_BIND_CODE(0x0044a7f0, nfs::shape20::LookupThenVirtual<0x44a670u, 0x18u>);
NFS_DIAGNOSTIC_CODE(0x0044a7f0, nfs::shape20::LookupThenVirtual<0x44a670u, 0x18u>);
NFS_BIND_CODE(0x0044a8d0, nfs::shape20::LookupThenVirtual<0x44a670u, 0x1cu>);
NFS_DIAGNOSTIC_CODE(0x0044a8d0, nfs::shape20::LookupThenVirtual<0x44a670u, 0x1cu>);
NFS_BIND_CODE(0x004476d0, nfs::shape20::PoolFreeFrom<NFS_COPY_LOCATION(data_0090DA68)>);
NFS_DIAGNOSTIC_CODE(0x004476d0, nfs::shape20::PoolFreeFrom<NFS_COPY_LOCATION(data_0090DA68)>);
NFS_BIND_CODE(0x00447670, nfs::shape20::ReleaseGlobalPair<NFS_COPY_LOCATION(data_0090DA68), NFS_COPY_LOCATION(data_0090DA6C)>);
NFS_DIAGNOSTIC_CODE(0x00447670, nfs::shape20::ReleaseGlobalPair<NFS_COPY_LOCATION(data_0090DA68), NFS_COPY_LOCATION(data_0090DA6C)>);

}  // namespace
