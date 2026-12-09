#include "game/attrib/types/type_registry.h"

#include "core/hook.h"

namespace nfs::attrib {

TypeRegistry* NFS_THISCALL ReserveTypes(TypeRegistry* self, unsigned capacity) {
    return self->Initialize(capacity);
}

TypeRegistry* InitTypes() {
    return TypeRegistry::Acquire();
}

void* NFS_THISCALL DestructTypes(TypeRegistry* self, unsigned flags) {
    return TypeRegistry::Delete(self, flags);
}

void ShutdownTypes() {
    TypeRegistry::Shutdown();
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x004548c0, nfs::attrib::ReserveTypes);
NFS_DIAGNOSTIC_CODE(0x004548c0, nfs::attrib::ReserveTypes);
NFS_BIND_CODE(0x00459ae0, nfs::attrib::InitTypes);
NFS_DIAGNOSTIC_CODE(0x00459ae0, nfs::attrib::InitTypes);
NFS_BIND_CODE(0x00455b40, nfs::attrib::DestructTypes);
NFS_DIAGNOSTIC_CODE(0x00455b40, nfs::attrib::DestructTypes);
NFS_BIND_CODE(0x00456b80, nfs::attrib::ShutdownTypes);
NFS_DIAGNOSTIC_CODE(0x00456b80, nfs::attrib::ShutdownTypes);
