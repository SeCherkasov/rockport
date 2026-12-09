#include "game/render/geometry/render_pools.h"
#include "game/memory/pools/objpool.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/location.h"
#include "core/original_data/shared/objects.h"

namespace nfs::shape20 {

// Back to the pool it came from, and the pool is named by a global rather than
// by the block's own header: `FastMem::Free` counts the free list from the size
// it is given, so a block returned to the wrong pool falls over later and
// elsewhere.
template <auto Pool>
void PoolFreeFrom(void* block) {
    ::nfs::memory::ObjPool::ReleaseObjectTo(
        *reinterpret_cast<::nfs::memory::ObjPool**>(Pool.Address()), block);
}

}  // namespace nfs::shape20

namespace {

NFS_BIND_CODE(0x00405f30, nfs::shape20::PoolFreeFrom<::nfs::render::kModelPool>);
NFS_DIAGNOSTIC_CODE(0x00405f30, nfs::shape20::PoolFreeFrom<::nfs::render::kModelPool>);

}  // namespace
