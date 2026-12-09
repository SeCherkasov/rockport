#include "game/containers/ordered_tree_navigation.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
}  // namespace nfs::stl



// CopyInto, zGameplay.obj.

namespace nfs::race {
// 0x005F46C0, 90 bytes. std::copy of a map range into an insert iterator
// passed by value (container, position): each element's value (node +0xC)
// is inserted at the position (0x005F2DE0, thiscall on the container,
// `ret 0xc`: out iterator, hint, value pointer), the position becomes the
// answer and is stepped (0x005E6320, thiscall on the iterator), and so is
// the source. The iterator is written to the hidden out pointer, which is
// also the answer. Cdecl.
using Copy5f46c0InsertFn = void** NFS_THISCALL(void* container, void** out,
                                               void* hint, void* value);

void** CopyInto_5f46c0(void** out, void* first, void* last, void* container,
                       void* position) {
    if (first != last) {
        do {
            void* inserted;
            position = *::nfs::CodeAt<Copy5f46c0InsertFn>(0x005f2de0u)(
                container, &inserted, position,
                static_cast<unsigned char*>(first) + 0xc);
            reinterpret_cast<::nfs::containers::OrderedTreeCursor16*>(&position)->Next();
            reinterpret_cast<::nfs::containers::OrderedTreeCursor16*>(&first)->Next();
        } while (first != last);
    }
    out[0] = container;
    out[1] = position;
    return out;
}

}  // namespace nfs::race

NFS_BIND_CODE(0x005f46c0, nfs::race::CopyInto_5f46c0);
NFS_DIAGNOSTIC_CODE(0x005f46c0, nfs::race::CopyInto_5f46c0);
