#include "game/attrib/instances/attrib.h"
#include "core/hook.h"

namespace nfs::attrib {

Class* NFS_THISCALL ClassRegister(Class* self, unsigned key, Class* receiverSelf) {
    return self->Register(key, receiverSelf);
}

Class* NFS_THISCALL ClassConstruct(Class* self, const ClassHeader* header,
                                  unsigned* owner) {
    return self->Initialize(header, owner);
}

bool NFS_THISCALL ClassAddCollection(Class* self, Collection* collection) {
    return self->AddCollection(collection);
}

Collection* NFS_THISCALL CollectionConstruct(Collection* self, Class* owner,
    Collection* parent, unsigned key, unsigned capacityHint) {
    return self->Initialize(owner, parent, key, capacityHint);
}

Collection* NFS_THISCALL CollectionConstructFromData(Collection* self,
    const CollectionHeader* header, unsigned* dataOwner) {
    return self->InitializeFromData(header, dataOwner);
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00457f10, nfs::attrib::ClassRegister);
NFS_DIAGNOSTIC_CODE(0x00457f10, nfs::attrib::ClassRegister);
NFS_BIND_CODE(0x0045c250, nfs::attrib::ClassConstruct);
NFS_DIAGNOSTIC_CODE(0x0045c250, nfs::attrib::ClassConstruct);
NFS_BIND_CODE(0x00457450, nfs::attrib::ClassAddCollection);
NFS_DIAGNOSTIC_CODE(0x00457450, nfs::attrib::ClassAddCollection);
NFS_BIND_CODE(0x00458c10, nfs::attrib::CollectionConstruct);
NFS_DIAGNOSTIC_CODE(0x00458c10, nfs::attrib::CollectionConstruct);
NFS_BIND_CODE(0x00457f90, nfs::attrib::CollectionConstructFromData);
NFS_DIAGNOSTIC_CODE(0x00457f90, nfs::attrib::CollectionConstructFromData);
