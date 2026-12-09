#include "game/array/element_lifetime.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/memory/runtime_memory.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::attrib {

// 0x5E3570 owns this exact array protocol; the unknown trailing bytes are not
// fields of the CollectionHandle prefix and are not inferred here.
void* NFS_THISCALL CollectionHandle::DeleteArrayOrObject(
    CollectionHandle* self, unsigned flags) {
    const unsigned char heldFlags = static_cast<unsigned char>(flags);
    if ((heldFlags & 2u) != 0) {
        void* const block = reinterpret_cast<void*>(reinterpret_cast<unsigned>(self) - 4u);
        int count;
        __builtin_memcpy(&count, block, sizeof(count));
        using DestroyFn = void NFS_THISCALL(CollectionHandle*);
        using ArrayDestroyFn = void NFS_STDCALL(void*, unsigned, int, DestroyFn*);
        ::nfs::array::DestroyElements(self, 0x1cu, count, reinterpret_cast<::nfs::array::ElementLifetimeCallback*>(&HandleRelease));
        if ((heldFlags & 1u) != 0) {
            memory::runtime::Release(block);
        }
        return block;
    }
    HandleRelease(self);
    if ((heldFlags & 1u) != 0) {
        memory::runtime::Release(self);
    }
    return self;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x005e3570, nfs::attrib::CollectionHandle::DeleteArrayOrObject);
NFS_DIAGNOSTIC_CODE(0x005e3570, nfs::attrib::CollectionHandle::DeleteArrayOrObject);
