#include "game/attrib/collections/collection_handle.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib {
// 0x0045A630: thiscall0/RET0. The explicit cursor remains alive through the
// whole operation. Native unwind bookkeeping is unchanged and not reconstructed.
void NFS_THISCALL CollectionHandle::CopyParentAttributes(CollectionHandle* self) {
    CollectionHandle cursor;
    Collection* const destination = ClaimParentForCopy(self, cursor);
    Collection::CopyAllAttributes(destination, &cursor, cursor.collection, true);
    ReleaseParentAfterCopy(cursor);
}

Collection* CollectionHandle::ClaimParentForCopy(CollectionHandle* self,
                                                CollectionHandle& cursor) {
    // The original tests only the low byte, then reads source+0x10 even when
    // that test produced null. Preserve the caller's existing validity promise.
    const unsigned char flags =
        *reinterpret_cast<const unsigned char*>(&self->flags);
    Collection* const source = (flags & 1) ? self->collection : nullptr;
    Collection* const parent = source->parent;

    cursor.unknown_00 = nullptr;
    cursor.collection = parent;
    cursor.base = 0;
    cursor.unknown_0c = 0;
    cursor.flags = 0;
    cursor.cursor_count = 0;

    if (parent != nullptr) {
        if (parent->data_owner == 0) {
            cursor.flags = 1;
        }
        cursor.base = parent->base;
        ++parent->ref_count;
    }
    return source;
}

void CollectionHandle::ReleaseParentAfterCopy(CollectionHandle& cursor) {
    // CopyAllAttributes borrows this record. Reload the held collection only
    // after that callback; it need not still name the initially claimed parent.
    Collection* const held = cursor.collection;
    if (held == nullptr) {
        return;
    }

    held->ReleaseReference();
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x0045a630, nfs::attrib::CollectionHandle::CopyParentAttributes);
NFS_DIAGNOSTIC_CODE(0x0045a630, nfs::attrib::CollectionHandle::CopyParentAttributes);
