#include "game/attrib/collections/collection_handle.h"
#include "core/hook.h"

namespace nfs::attrib {

// 0x0045A840: resolve/cache first, retaining the reference's ownership;
// replacing the destination then takes the handle's independent reference.
void NFS_THISCALL CollectionHandle::ResolveReference(
    CollectionHandle* self, CollectionRef* source) {
    self->SetCollection(source->ResolveOrDefault());
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x0045a840, nfs::attrib::CollectionHandle::ResolveReference);
NFS_DIAGNOSTIC_CODE(0x0045a840, nfs::attrib::CollectionHandle::ResolveReference);
