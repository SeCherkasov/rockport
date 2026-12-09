#include "game/world/original_data/world_object_slots.h"
#include "core/field.h"
#include "game/containers/linked_list.h"
#include "game/runtime/exit_registry.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/file/legacy/file.h"
#include "game/memory/legacy/memory.h"
#include "game/memory/pools/objpool.h"
#include "game/string/string.h"
#include "core/original_data/shared/objects.h"

// AdoptTaggedBlock, zWorld.obj.

namespace nfs::sweep19 {
namespace {
containers::RingLinks* AdoptedTaggedBlocksRing() {
    return reinterpret_cast<containers::RingLinks*>(NFS_AT(helicopterPolygonRing));
}
void ReleaseAdoptedTaggedBlocks() {
    auto* const ring = AdoptedTaggedBlocksRing();
    // These hooks live inside archive chunks. The archive loader owns their storage.
    while (ring->next != ring) {
        auto* const node = static_cast<containers::RingLinks*>(ring->next);
        node->Unlink();
        containers::RingLinks::InitializeSentinel(node);
    }
}
int InitializeAdoptedTaggedBlocks() {
    containers::RingLinks::InitializeSentinel(AdoptedTaggedBlocksRing());
    return runtime::ExitRegistry::RegisterAtExit(&ReleaseAdoptedTaggedBlocks);
}

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x0074B3A0. Adopts a raw block whose first word is the tag 0x00034159 into
// the list at 0x009B0BC0: the header is rounded up to the next 16-byte
// boundary, its +0x14 points at the payload just past it, its +0x10 is forced
// to at least 1, and the whole is pushed onto the list at 0x009B0BC4.
int AdoptTaggedBlock_74b3a0(void* block) {
    if (At<unsigned>(block, 0x0) != 0x00034159u) {
        return 0;
    }
    const unsigned header = (reinterpret_cast<unsigned>(block) + 0x17u) &
                            0xfffffff0u;
    At<unsigned>(reinterpret_cast<void*>(header), 0x14) = header + 0x18u;
    if (At<unsigned>(reinterpret_cast<void*>(header), 0x10) == 0u) {
        At<unsigned>(reinterpret_cast<void*>(header), 0x10) = 1u;
    }
    const unsigned tail = Global<unsigned>(NFS_AT(helicopterPolygonRing, __builtin_offsetof(::nfs::copy::HelicopterPolygonRing, previous)));
    Global<unsigned>(tail) = header;
    Global<unsigned>(NFS_AT(helicopterPolygonRing, __builtin_offsetof(::nfs::copy::HelicopterPolygonRing, previous))) = header;
    At<unsigned>(reinterpret_cast<void*>(header), 0x4) = tail;
    At<::NfsPtr>(reinterpret_cast<void*>(header), __builtin_offsetof(::nfs::copy::HelicopterPolygonRing, next)) = reinterpret_cast<void*>(NFS_AT(helicopterPolygonRing));
    return 1;
}

}  // namespace nfs::sweep19

NFS_BIND_CODE(0x0074b3a0, nfs::sweep19::AdoptTaggedBlock_74b3a0);
NFS_DIAGNOSTIC_CODE(0x0074b3a0, nfs::sweep19::AdoptTaggedBlock_74b3a0);

NFS_BIND_CODE(0x0088cec0, nfs::sweep19::InitializeAdoptedTaggedBlocks);
NFS_DIAGNOSTIC_CODE(0x0088cec0, nfs::sweep19::InitializeAdoptedTaggedBlocks);
