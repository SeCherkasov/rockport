#include "game/world/triggers/world_publication.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
void NFS_THISCALL EraseSubtree_779ea0(void* self, void* root);
}  // namespace nfs::stl



// ClearTree, zWorld2.obj.

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x0077CE10, 57 bytes. Clears the tree held at +0x8 of the object whose
// pointer sits at 0x009B3904: erases the subtree under the header's +0x4
// (0x00779EA0, thiscall, `ret 0x4`), resets the header (+0x4, +0x0, +0x8
// to itself, re-read from the tree each time) and the count +0x8, then
// sets the first byte of the object. Cdecl, bare `ret`.
using Clear77ce10EraseFn = void NFS_THISCALL(void* tree, void* root);

void ClearTree_77ce10() {
    void* const tree = At<void*>(NFS_OBJ(publishedWorldTriggerManager), 0x8);
    ::nfs::Named<Clear77ce10EraseFn>(&::nfs::stl::EraseSubtree_779ea0)(
        tree, At<void*>(At<void*>(tree, 0x4), 0x4));
    void* header = At<void*>(tree, 0x4);
    At<void*>(header, 0x4) = header;
    header = At<void*>(tree, 0x4);
    At<unsigned>(tree, 0x8) = 0;
    At<void*>(header, 0x0) = header;
    header = At<void*>(tree, 0x4);
    At<void*>(header, 0x8) = header;
    At<unsigned char>(NFS_OBJ(publishedWorldTriggerManager), 0x0) = 1;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x0077ce10, nfs::world::ClearTree_77ce10);
NFS_DIAGNOSTIC_CODE(0x0077ce10, nfs::world::ClearTree_77ce10);
