#include "core/field.h"
#include "game/world/original_data/streaming_bounds_registry.h"
#include "game/containers/linked_list.h"
#include "game/runtime/exit_registry.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/memory/legacy/memory.h"
#include "game/stl/legacy/nodetraits.h"
#include "game/stl/trees/tree.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl {

  // 0x005d7930
void NFS_THISCALL VectorFree_6813d0(void* self);

}  // namespace nfs::stl

namespace nfs::sweep47 {

namespace {

containers::RingLinks* BoundsRegistry() {
    return reinterpret_cast<containers::RingLinks*>(NFS_AT(streamingBoundsRegistry));
}
__attribute__((force_align_arg_pointer, no_icf, optimize("no-optimize-sibling-calls")))
void NFS_THISCALL DrainBoundsRegistry(void* storage) {
    static_cast<containers::RingLinks*>(storage)->ClearDestroying(&stl::VectorFree_6813d0, 0x1cu);
}
void ReleaseBoundsRegistry() { DrainBoundsRegistry(BoundsRegistry()); }
int InitializeBoundsRegistry() {
    containers::RingLinks::InitializeSentinel(BoundsRegistry());
    return runtime::ExitRegistry::RegisterAtExit(&ReleaseBoundsRegistry);
}

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(self) + offset);
}

}  // namespace

// Unlink one record from a circular list whose sentinel is the address
// 0x0092C5B8 itself, then give the node back to the small-block pool. The tag
// word the record has to carry is 0x8003B900, which is not an address in this
// image and is not in the string table either; it stays a number.
int UnloaderBounds(void* record) {
    if (At<unsigned>(record, 0x0) != 0x8003b900u) {
        return 0;
    }

    void* const head = reinterpret_cast<void*>(NFS_AT_INT(streamingBoundsRegistry));
    void* node = *reinterpret_cast<void**>(NFS_AT_INT(streamingBoundsRegistry));
    while (node != head) {
        if (At<void*>(node, 0x8) == record) {
            void* const previous = At<void*>(node, 0x4);
            void* const next = At<void*>(node, 0x0);
            At<void*>(previous, 0x0) = next;
            At<void*>(next, 0x4) = previous;
            nfs::stl::VectorFree_6813d0(node);
            nfs::memory::PoolFree(node, 0x1c, nullptr);
            return 1;
        }
        node = At<void*>(node, 0x0);
    }
    return 1;
}

}  // namespace nfs::sweep47

NFS_BIND_CODE(0x00683570, nfs::sweep47::UnloaderBounds);
NFS_DIAGNOSTIC_CODE(0x00683570, nfs::sweep47::UnloaderBounds);

NFS_BIND_CODE(0x00682e70, nfs::sweep47::DrainBoundsRegistry);
NFS_DIAGNOSTIC_CODE(0x00682e70, nfs::sweep47::DrainBoundsRegistry);
NFS_BIND_CODE(0x00887bd0, nfs::sweep47::InitializeBoundsRegistry);
NFS_DIAGNOSTIC_CODE(0x00887bd0, nfs::sweep47::InitializeBoundsRegistry);
