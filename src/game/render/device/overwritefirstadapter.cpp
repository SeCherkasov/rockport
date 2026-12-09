#include "game/memory/pools/slotpool.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"
#include "core/original_data/location.h"
#include "game/render/original_data/objects.h"

namespace nfs::memory {
}  // namespace nfs::memory

namespace nfs::shape14 {

// The same wrapper around the other of the two targets.
template <auto Global>
void* OverwriteFirstAdapter(void*) {
    return reinterpret_cast<::nfs::memory::SlotPool*>(*reinterpret_cast<void**>(Global.Address()))->Allocate();
}

}  // namespace nfs::shape14

namespace {

NFS_BIND_CODE(0x006be170, nfs::shape14::OverwriteFirstAdapter<NFS_COPY_LOCATION(bss_00982A8C)>);
NFS_DIAGNOSTIC_CODE(0x006be170, nfs::shape14::OverwriteFirstAdapter<NFS_COPY_LOCATION(bss_00982A8C)>);

}  // namespace
