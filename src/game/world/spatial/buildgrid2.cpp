#include "game/world/triggers/world_publication.h"
#include "game/world/triggers/wtriggermanager.h"
#include "core/field.h"
#include "game/world/collision/collision_world_publication.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

#include "game/memory/legacy/memory.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
void NFS_THISCALL EraseSubtree_779ea0(void* self, void* root);
}  // namespace nfs::stl
namespace nfs::world {
void* NFS_THISCALL Construct_789000(void* self);
}  // namespace nfs::world



// Grid rebuild helpers -- belongs next to world/buildgrid.cpp.

namespace nfs::world {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x007890C0, 195 bytes. Called twice from 0x00789650 before WGrid::Init:
// a 0x10-byte object from gFastMem (0x005D29D0) is built by 0x00789000
// (null when the pool refused) and stored at 0x009B3904; the tree at its
// +8 loses its nodes (0x00779EA0 on the root, header+4) and its header is
// reset to point at itself (+4, then size +8 = 0, +0, +8); the byte at the
// object is set to 1. Then, for i below the count at +0x38 of the object
// at 0x009B3890 (re-read every turn), the word at the literal address
// 0x10 + i loses bit 0x40000 when bit 0x20000 is set -- the original
// walks a byte at a time over dwords from address 0x10. Cdecl, no
// arguments, `ret`; the EH frame only unwinds.
using Reset7890c0BuildFn = void* NFS_THISCALL(void* self);
using Reset7890c0EraseFn = void NFS_THISCALL(void* tree, void* root);

void Reset_7890c0() {
    void* object = ::nfs::memory::FastMemAlloc(
        ::nfs::memory::kFastMem, 0x10u, nullptr);
    if (object != nullptr) {
        object = ::nfs::Named<Reset7890c0BuildFn>(&::nfs::world::Construct_789000)(object);
    }
    NFS_OBJ(publishedWorldTriggerManager) = static_cast<WTriggerManager*>(object);
    void* const tree = At<void*>(object, 0x8);
    ::nfs::Named<Reset7890c0EraseFn>(&::nfs::stl::EraseSubtree_779ea0)(
        tree, At<void*>(At<void*>(tree, 0x4), 0x4));
    void* header = At<void*>(tree, 0x4);
    At<void*>(header, 0x4) = header;
    header = At<void*>(tree, 0x4);
    At<unsigned>(tree, 0x8) = 0u;
    At<void*>(header, 0x0) = header;
    header = At<void*>(tree, 0x4);
    At<void*>(header, 0x8) = header;
    At<unsigned char>(NFS_OBJ(publishedWorldTriggerManager), 0x0) = 1;
    if (At<unsigned>(::nfs::world::CollisionWorld().root, 0x38) != 0) {
        unsigned char* const base = ::nfs::Opaque(
            reinterpret_cast<unsigned char*>(0x10u));
        unsigned index = 0;
        do {
            unsigned* const word =
                reinterpret_cast<unsigned*>(base + index);
            const unsigned flags = *word;
            if ((flags & 0x20000u) != 0) {
                *word = flags & 0xfffbffffu;
            }
            ++index;
        } while (index < At<unsigned>(::nfs::world::CollisionWorld().root, 0x38));
    }
}

}  // namespace nfs::world

NFS_BIND_CODE(0x007890c0, nfs::world::Reset_7890c0);
NFS_DIAGNOSTIC_CODE(0x007890c0, nfs::world::Reset_7890c0);
