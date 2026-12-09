#include "game/memory/pools/pooled_list_nodes.h"
#include "game/memory/scalar_deleting_storage.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/legacy/class_008a1e80.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// DrainPooledList, zFe2.obj.

namespace nfs::frontend {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}
// 0x00466440 nfs::memory::PooledListNodes::Release.

}  // namespace

// 0x0059C930, and 0x0059D4A0 byte for byte beside it. Put the object back on
// vtable 0x008A1E80 and drain the circular list at +0x8, unlinking each node
// before it goes back to the pool. The head is re-read after every release
// because that is what the original does.
void NFS_THISCALL DrainPooledList_59c930(void* self) {
    auto* const list = static_cast<::nfs::frontend::Class_008A1E80*>(self);
    void* const head = reinterpret_cast<char*>(self) + 0x8;
    list->field_0 = NFS_AT(rdata_008A1E80);
    while (At<void*>(head, 0x0) != head) {
        void* const node = At<void*>(head, 0x0);
        void* const next = At<void*>(node, 0x0);
        void* const previous = At<void*>(node, 0x4);
        At<void*>(previous, 0x0) = next;
        At<void*>(next, 0x4) = previous;
        ::nfs::memory::PooledListNodes::Release(node);
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0059c930, nfs::frontend::DrainPooledList_59c930);
NFS_DIAGNOSTIC_CODE(0x0059c930, nfs::frontend::DrainPooledList_59c930);
NFS_BIND_CODE(0x0059d4a0, nfs::frontend::DrainPooledList_59c930);
NFS_DIAGNOSTIC_CODE(0x0059d4a0, nfs::frontend::DrainPooledList_59c930);

NFS_BIND_CODE(0x0059c970,
    nfs::memory::DeleteOwnedStorage<0x0059c970, &nfs::frontend::DrainPooledList_59c930>);
NFS_DIAGNOSTIC_CODE(0x0059c970,
    nfs::memory::DeleteOwnedStorage<0x0059c970, &nfs::frontend::DrainPooledList_59c930>);
NFS_BIND_CODE(0x005a6500,
    nfs::memory::DeleteOwnedStorage<0x005a6500, &nfs::frontend::DrainPooledList_59c930>);
NFS_DIAGNOSTIC_CODE(0x005a6500,
    nfs::memory::DeleteOwnedStorage<0x005a6500, &nfs::frontend::DrainPooledList_59c930>);
