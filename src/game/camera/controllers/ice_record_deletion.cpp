#include "game/array/element_lifetime.h"
#include "game/camera/controllers/ice_manager.h"
#include "game/memory/runtime_memory.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::camera {

// Native 47ee50: flags are captured by low byte before any destruction.
void* NFS_THISCALL ICERecord::DeleteArrayOrObject(ICERecord* self, unsigned flags) {
    const unsigned char heldFlags = static_cast<unsigned char>(flags);
    if ((heldFlags & 2u) != 0) {
        void* const block = reinterpret_cast<void*>(reinterpret_cast<unsigned>(self) - 4u);
        int count;
        __builtin_memcpy(&count, block, sizeof(count));
        using DestroyFn = void NFS_THISCALL(void*);
        using ArrayDestroyFn = void NFS_STDCALL(void*, unsigned, int, DestroyFn*);
        ::nfs::array::DestroyElements(self, 0x14u, count,
                                                reinterpret_cast<::nfs::array::ElementLifetimeCallback*>(&DestroyICERecordNodes));
        if ((heldFlags & 1u) != 0) {
            memory::runtime::Release(block);
        }
        return block;
    }
    DestroyICERecordNodes(self);
    if ((heldFlags & 1u) != 0) {
        memory::runtime::Release(self);
    }
    return self;
}

}  // namespace nfs::camera

NFS_BIND_CODE(0x0047ee50, nfs::camera::ICERecord::DeleteArrayOrObject);
NFS_DIAGNOSTIC_CODE(0x0047ee50, nfs::camera::ICERecord::DeleteArrayOrObject);
