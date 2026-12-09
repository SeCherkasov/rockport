#include "game/attrib/images/attribute_pack.h"
#include "game/attrib/images/frontend_attributes.h"
#include "game/attrib/database/frontend_loading.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::attrib {
int NFS_THISCALL VPak_FindEntry(AttributePack* self, const char* name) {
    return self->FindEntry(name);
}
ChunkImage* VPakLoadEntry(AttributePack* self, const char* name, void** copiedData,
                         unsigned heapFlags) {
    return self->LoadEntry(name, copiedData, heapFlags);
}
void Attrib_FrontendLoad(bool temporaryAllocator) {
    FrontendAttributes::Load(temporaryAllocator);
}
}  // namespace nfs::attrib

NFS_BIND_CODE(0x0064af20, nfs::attrib::VPak_FindEntry);
NFS_DIAGNOSTIC_CODE(0x0064af20, nfs::attrib::VPak_FindEntry);
NFS_BIND_CODE(0x00664430, nfs::attrib::VPakLoadEntry);
NFS_DIAGNOSTIC_CODE(0x00664430, nfs::attrib::VPakLoadEntry);
NFS_BIND_CODE(0x00664500, nfs::attrib::Attrib_FrontendLoad);
NFS_DIAGNOSTIC_CODE(0x00664500, nfs::attrib::Attrib_FrontendLoad);
