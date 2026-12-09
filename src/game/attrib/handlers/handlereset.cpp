#include "game/attrib/instances/attrib.h"

#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
}  // namespace nfs::attrib



// Two ways of pointing a handle at somebody else's collection.
//
// The first copies a whole collection into the one this handle owns; the
// second resolves a CollectionRef and binds the handle to whatever it names.
// Both are thiscall with one stack argument and both end on `ret 0x4`.

namespace nfs::attrib {
// 0x0045A700, thiscall, one stack argument, `ret 0x4`.
//
// Everything this handle holds is thrown away and rebuilt from the handle the
// caller names. The collection it works on is its own only when it owns its
// data: the flag at 0x0045A703 decides that, and a handle that does not own
// its data is handed a null collection at both points below, which makes the
// copy a walk that writes nowhere and the reparenting a no-op.
//
// The source handle's parent is read AFTER the copy (0x0045A72C), not before,
// and it is read as a key rather than as a collection, because the parent is
// then looked up afresh in the class. A source with no collection, or a
// collection with no parent, answers nought, which SetParentByKey takes as
// "no parent".
//
// The `mov ecx,ebp` in front of the copy at 0x0045A725 is dead: 0x00459700
// writes ecx before it reads it, so the value never reaches the callee. It is
// written out here as the stdcall attrib.h declares, which is what the four
// pushes say.
void NFS_THISCALL CollectionHandle::CopyAttributesFrom(CollectionHandle* self,
                                        CollectionHandle* source) {
    Collection* const mine =
        (self->flags & kHandleFlagOwnsData) != 0 ? self->collection : nullptr;

    mine->DestroyValues();
    Collection::CopyAllAttributes(mine, source, source->collection, false);

    unsigned parent_key = 0;
    if (const Collection* const from = source->collection) {
        if (const Collection* const parent = from->parent) {
            parent_key = parent->name_key;
        }
    }

    // 0x0045A741. The flag is asked a second time, and the collection with
    // it: both have to hold for the parent to move.
    if ((self->flags & kHandleFlagOwnsData) != 0 &&
        self->collection != nullptr) {
        Collection::SetParentByKey(self->collection, parent_key);
    }
}

// 0x0045A7E0, thiscall, one stack argument, `ret 0x4`.
//
// A CollectionRef names its collection by two keys and caches the collection
// itself at eight once somebody has looked it up. This resolves that cache if
// it is empty and binds the handle to the answer; nothing resolvable means the
// handle is bound to nothing, which is a legal state and what
// HandleSetCollection is given on three of the four ways out.
//
// The cached collection takes a reference of its own (0x0045A82C) and the one
// already cached does not take a second: the increment sits on the path that
// has just filled the cache, not on the path that found it filled.
void NFS_THISCALL CollectionHandle::SetReference(CollectionHandle* self,
                                                CollectionRef* source) {
    self->SetCollection(source->Resolve());
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x0045a700, nfs::attrib::CollectionHandle::CopyAttributesFrom);
NFS_DIAGNOSTIC_CODE(0x0045a700, nfs::attrib::CollectionHandle::CopyAttributesFrom);
NFS_BIND_CODE(0x0045a7e0, nfs::attrib::CollectionHandle::SetReference);
NFS_DIAGNOSTIC_CODE(0x0045a7e0, nfs::attrib::CollectionHandle::SetReference);
