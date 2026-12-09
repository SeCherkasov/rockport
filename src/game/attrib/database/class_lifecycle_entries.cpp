#include "game/attrib/instances/attrib.h"
#include "game/attrib/database/deferred_destruction.h"
#include "core/hook.h"

namespace nfs::attrib {
namespace detail {
void ReleaseCapturedEntryArray(void* entries, unsigned buckets);
}

void NFS_THISCALL TableFreeEntries(IndexTable* self) {
    // The old entry also receives EntryTable and Collection prefixes. Read
    // the shared allocation words without treating one layout as another.
    void* entries;
    __builtin_memcpy(&entries, self, sizeof(entries));
    if (entries != nullptr) {
        unsigned buckets;
        __builtin_memcpy(&buckets,
            reinterpret_cast<const unsigned char*>(self) + sizeof(entries),
            sizeof(buckets));
        detail::ReleaseCapturedEntryArray(entries, buckets);
    }
}

void NFS_THISCALL ClassUnregister(Class* self) { self->Unregister(); }
void NFS_THISCALL ClassCollectionTableClear(IndexTable* self) {
    self->ClearCollections();
}
void NFS_THISCALL ClassDestruct(Class* self) { self->Destroy(); }
void* NFS_THISCALL ClassDeleteDestruct(Class* self, unsigned flags) {
    return detail::DeleteClassWithFlags(self, flags);
}
void NFS_THISCALL ClassDelete(void* self) {
    Class::Delete(static_cast<Class*>(self));
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x0045c4d0, nfs::attrib::ClassDestruct);
NFS_DIAGNOSTIC_CODE(0x0045c4d0, nfs::attrib::ClassDestruct);
NFS_BIND_CODE(0x0045ac50, nfs::attrib::ClassCollectionTableClear);
NFS_DIAGNOSTIC_CODE(0x0045ac50, nfs::attrib::ClassCollectionTableClear);
NFS_BIND_CODE(0x004539d0, nfs::attrib::TableFreeEntries);
NFS_DIAGNOSTIC_CODE(0x004539d0, nfs::attrib::TableFreeEntries);
NFS_BIND_CODE(0x00457f70, nfs::attrib::ClassUnregister);
NFS_DIAGNOSTIC_CODE(0x00457f70, nfs::attrib::ClassUnregister);
NFS_BIND_CODE(0x0045c5c0, nfs::attrib::ClassDeleteDestruct);
NFS_DIAGNOSTIC_CODE(0x0045c5c0, nfs::attrib::ClassDeleteDestruct);
NFS_BIND_CODE(0x0045c6a0, nfs::attrib::ClassDelete);
NFS_DIAGNOSTIC_CODE(0x0045c6a0, nfs::attrib::ClassDelete);

// Exact native thiscall-zero relay aliases of this existing owner entry.
NFS_BIND_CODE(0x0045bf80, nfs::attrib::ClassCollectionTableClear);
NFS_DIAGNOSTIC_CODE(0x0045bf80, nfs::attrib::ClassCollectionTableClear);
NFS_BIND_CODE(0x0045c020, nfs::attrib::ClassCollectionTableClear);
NFS_DIAGNOSTIC_CODE(0x0045c020, nfs::attrib::ClassCollectionTableClear);
