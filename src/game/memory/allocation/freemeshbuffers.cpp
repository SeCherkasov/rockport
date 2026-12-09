#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

#include "game/memory/pools/slotpool.h"
#include "game/render/geometry/mesh_buffers.h"

namespace nfs::memory {

// 0x006C97A0 forwards the pool returned in EAX by 0x00463CA0.
ObjPool* ReleaseMeshBuffer(void* block) {
    const auto* const manager = *reinterpret_cast<render::MeshBufferListState* const*>(
        NFS_AT(bss_00982D10));
    return manager->pool->objects.ReleaseObject(block);
}

}  // namespace nfs::memory

NFS_BIND_CODE(0x006c97a0, nfs::memory::ReleaseMeshBuffer);
NFS_DIAGNOSTIC_CODE(0x006c97a0, nfs::memory::ReleaseMeshBuffer);
