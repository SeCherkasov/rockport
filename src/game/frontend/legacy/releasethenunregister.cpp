#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/storage/fixed_cell_pools.h"
#include "platform/win32/collidewatch.h"
#include "core/original_data/location.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::shape8 {

// The argument is let go through its first virtual and then struck off a list
// the fixed object keeps.
template <auto Object, auto Release>
unsigned ReleaseThenUnregister(void* a) {
    void** vtable = *reinterpret_cast<void***>(a);
    reinterpret_cast<void (NFS_THISCALL *)(void*, unsigned)>(vtable[0])(a, 0u);
    return Release(
        reinterpret_cast<::nfs::frontend::FEFixedCellPool*>(Object.Address()), a);
}

}  // namespace nfs::shape8

namespace {

NFS_BIND_CODE(0x005bb310, nfs::shape8::ReleaseThenUnregister<NFS_COPY_LOCATION(bss_0091DD3C), &nfs::frontend::FEFixedCellPool::ReleaseObjectsRaw>);
NFS_DIAGNOSTIC_CODE(0x005bb310, nfs::shape8::ReleaseThenUnregister<NFS_COPY_LOCATION(bss_0091DD3C), &nfs::frontend::FEFixedCellPool::ReleaseObjectsRaw>);
NFS_BIND_CODE(0x005bcb50, nfs::shape8::ReleaseThenUnregister<NFS_COPY_LOCATION(bss_0091DD0C), &nfs::frontend::FEFixedCellPool::ReleaseTracksRaw>);
NFS_DIAGNOSTIC_CODE(0x005bcb50, nfs::shape8::ReleaseThenUnregister<NFS_COPY_LOCATION(bss_0091DD0C), &nfs::frontend::FEFixedCellPool::ReleaseTracksRaw>);

}  // namespace
