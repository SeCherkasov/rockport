#include "game/array/element_lifetime.h"
#include "game/frontend/scripts/fekeytrack.h"
#include "game/memory/runtime_memory.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend {

// Native 5bf130: flags are captured by low byte before any destruction.
void* NFS_THISCALL FEKeyTrack::DeleteArrayOrObject(FEKeyTrack* self, unsigned flags) {
    const unsigned char heldFlags = static_cast<unsigned char>(flags);
    if ((heldFlags & 2u) != 0) {
        void* const block = reinterpret_cast<void*>(reinterpret_cast<unsigned>(self) - 4u);
        int count;
        __builtin_memcpy(&count, block, sizeof(count));
        using DestroyFn = void NFS_THISCALL(FEKeyTrack*);
        using ArrayDestroyFn = void NFS_STDCALL(void*, unsigned, int, DestroyFn*);
        ::nfs::array::DestroyElements(self, 0x38u, count,
                                                reinterpret_cast<::nfs::array::ElementLifetimeCallback*>(&FEKeyTrack::Destroy));
        if ((heldFlags & 1u) != 0) {
            memory::runtime::Release(block);
        }
        return block;
    }
    FEKeyTrack::Destroy(self);
    if ((heldFlags & 1u) != 0) {
        memory::runtime::Release(self);
    }
    return self;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005bf130, nfs::frontend::FEKeyTrack::DeleteArrayOrObject);
NFS_DIAGNOSTIC_CODE(0x005bf130, nfs::frontend::FEKeyTrack::DeleteArrayOrObject);
