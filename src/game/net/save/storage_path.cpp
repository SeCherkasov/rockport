#include "game/net/save/realmciface_memcardinterfaceimpl.h"
#include "game/file/filesystem/path_service.h"
#include "game/frontend/save/realmciface_memcardinterface.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::save {
char* SaveStorageBackend::SetRootPath(const char* path) {
    return file::PathService::Resolve(rootPath, path, sizeof(rootPath));
}
}
namespace nfs::net {
char* NFS_THISCALL SetPath_7f4c7a(void* self, const char* path) {
    return static_cast<RealmcIface_MemcardInterfaceImpl*>(self)->SetRootPath(path);
}
char* NFS_THISCALL SetInterfacePath(void* self, const char* path) {
    return static_cast<frontend::RealmcIface_MemcardInterface*>(self)->SetRootPath(path);
}
}
namespace nfs::frontend {
char* RealmcIface_MemcardInterface::SetRootPath(const char* path) {
    return static_cast<net::RealmcIface_MemcardInterfaceImpl*>(field_0)->SetRootPath(path);
}
}
NFS_BIND_CODE(0x007f4c7a, nfs::net::SetPath_7f4c7a);
NFS_DIAGNOSTIC_CODE(0x007f4c7a, nfs::net::SetPath_7f4c7a);
NFS_BIND_CODE(0x007f3d00, nfs::net::SetInterfacePath);
NFS_DIAGNOSTIC_CODE(0x007f3d00, nfs::net::SetInterfacePath);
