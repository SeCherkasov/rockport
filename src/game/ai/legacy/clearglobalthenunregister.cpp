#include "core/hook.h"
#include "core/original_data/location.h"
#include "game/memory/scalar_deleting_storage.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"
#include "game/sim/registered_interface.h"
#include "core/original_data/shared/objects.h"

namespace nfs::shape32 {

namespace {

using UnregisterFn = void* NFS_THISCALL(void*, const void*);

}  // namespace

// 0x004103D0 and three copies. A global emptied, the vtable put back to the
// base's, and the object struck off the registry its +0x04 points at. The
// vtable is the same word in all four; only the global differs.
template <auto Global>
void NFS_THISCALL ClearGlobalThenUnregister(void* self) {
    auto* const obj = static_cast<::nfs::sim::RegisteredInterface*>(self);
    *reinterpret_cast<unsigned*>(Global.Address()) = 0u;
    obj->table = NFS_AT(sharedUnitAndBaseInterface, 4u);
    CodeAddress<UnregisterFn*>(0x005d5a50u)(obj->registry, self);
}

}  // namespace nfs::shape32

NFS_BIND_CODE(0x004103d0, nfs::shape32::ClearGlobalThenUnregister<NFS_COPY_LOCATION(bss_0092C674)>);
NFS_DIAGNOSTIC_CODE(0x004103d0, nfs::shape32::ClearGlobalThenUnregister<NFS_COPY_LOCATION(bss_0092C674)>);
NFS_BIND_CODE(0x00410440,
            nfs::memory::DeleteOwnedStorage<0x00410440,
                &nfs::shape32::ClearGlobalThenUnregister<NFS_COPY_LOCATION(bss_0092C674)>>);
NFS_DIAGNOSTIC_CODE(0x00410440,
            nfs::memory::DeleteOwnedStorage<0x00410440,
                &nfs::shape32::ClearGlobalThenUnregister<NFS_COPY_LOCATION(bss_0092C674)>>);
NFS_BIND_CODE(0x00410770, nfs::shape32::ClearGlobalThenUnregister<NFS_COPY_LOCATION(bss_0092C67C)>);
NFS_DIAGNOSTIC_CODE(0x00410770, nfs::shape32::ClearGlobalThenUnregister<NFS_COPY_LOCATION(bss_0092C67C)>);
NFS_BIND_CODE(0x004107e0,
            nfs::memory::DeleteOwnedStorage<0x004107e0,
                &nfs::shape32::ClearGlobalThenUnregister<NFS_COPY_LOCATION(bss_0092C67C)>>);
NFS_DIAGNOSTIC_CODE(0x004107e0,
            nfs::memory::DeleteOwnedStorage<0x004107e0,
                &nfs::shape32::ClearGlobalThenUnregister<NFS_COPY_LOCATION(bss_0092C67C)>>);
