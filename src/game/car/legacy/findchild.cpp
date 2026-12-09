#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl



// FindChild, zPhysicsBehaviors.obj.

namespace nfs::car {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// 0x006B03E0, 153 bytes. EnumerateChildren: the child list comes from slot
// +0x18 of the sub-object at +0xC; when there is none the visitor comes
// straight back. Every node's object ([node+8]) is asked for interface
// 0x0068B7E0 (0x005D59F0, `ret 0x4`); a found child is matched on slot
// +0x58: an empty answer matches only when this - 0x54 is null (the
// `neg; sbb; and` at 0x006B042B), otherwise both +4 words must agree.
// Matches go to the visitor's slot +0x00, and a false answer stops the
// walk. The end of the list is re-read from the list every step. Answers
// the visitor. Thiscall, `ret 0x4`.
using List6b03e0Fn = void* NFS_THISCALL(void* self);
using Find6b03e0Fn = void* NFS_THISCALL(void* list, unsigned key);

// 0x006B0480, 115 bytes. Find a child by name: a name equal to the empty
// name at 0x0091DDBC answers null. The child list comes from slot +0x18 of
// the sub-object at +0xC (null answers null); every node's object is asked
// for interface 0x0068B7E0 (0x005D59F0, `ret 0x4`), and a found child's
// slot +0x08 writes its name into the caller's own argument slot (`lea
// eax,[esp+0x14]` at 0x006B04CC) and answers a pointer to it; the first
// whose name equals the wanted one is the answer. The list end is re-read
// every step. Thiscall, `ret 0x4`.
using Name6b0480Fn = unsigned* NFS_THISCALL(void* child, unsigned* out);

void* NFS_THISCALL FindChild_6b0480(void* self, unsigned name) {
    const unsigned wanted = name;
    if (wanted == NFS_OBJ(sharedNullGameKey)) {
        return nullptr;
    }
    void* const face = static_cast<unsigned char*>(self) + 0xc;
    void* const list = Slot<List6b03e0Fn>(face, 0x18)(face);
    if (list == nullptr) {
        return nullptr;
    }
    void* const head = At<void*>(list, 0x4);
    void* node = At<void*>(head, 0x0);
    if (node == head) {
        return nullptr;
    }
    do {
        void* const object = At<void*>(node, 0x8);
        void* const child = ::nfs::Named<Find6b03e0Fn>(&::nfs::stl::SortedFindValue8)(
            At<void*>(object, 0x4), CodeAddress(0x0068b7e0u));
        if (child != nullptr &&
            *Slot<Name6b0480Fn>(child, 0x8)(child, &name) == wanted) {
            return child;
        }
        node = At<void*>(node, 0x0);
    } while (node != At<void*>(list, 0x4));
    return nullptr;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x006b0480, nfs::car::FindChild_6b0480);
NFS_DIAGNOSTIC_CODE(0x006b0480, nfs::car::FindChild_6b0480);
