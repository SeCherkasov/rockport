#include "game/attrib/instances/attrib.h"
#include "core/hook.h"

namespace nfs::attrib {

void* FindValueHandler(unsigned key) {
    return ValueType::HandlerFor(key);
}
ValueType* NFS_THISCALL FindValueType(void* database, unsigned key) {
    return static_cast<Database*>(database)->FindValueType(key);
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00626c50, nfs::attrib::FindValueHandler);
NFS_DIAGNOSTIC_CODE(0x00626c50, nfs::attrib::FindValueHandler);
NFS_BIND_CODE(0x004574f0, nfs::attrib::FindValueType);
NFS_DIAGNOSTIC_CODE(0x004574f0, nfs::attrib::FindValueType);
