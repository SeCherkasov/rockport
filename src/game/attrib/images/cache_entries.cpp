#include "game/attrib/database/cache.h"
#include "game/attrib/images/image_cache.h"
#include "game/attrib/images/frontend_attributes.h"
#include "core/hook.h"

namespace nfs::attrib {
void NFS_THISCALL BufferOwnerRelease(void*, unsigned key, void*, unsigned) {
    AttributeBufferCache::ReleaseReference(key);
}
bool RegisterBuffer(const char* name, void* data, unsigned size) {
    return AttributeBufferCache::Register(name, data, size);
}
bool UnregisterBuffer(const char* name) {
    return AttributeBufferCache::Unregister(name);
}
void UnregisterImage(const char* name) { AttributeImageCache::Unregister(name); }
void FrontendUnload() { FrontendAttributes::Unload(); }
}  // namespace nfs::attrib

NFS_BIND_CODE(0x0065f4f0, nfs::attrib::BufferOwnerRelease);
NFS_DIAGNOSTIC_CODE(0x0065f4f0, nfs::attrib::BufferOwnerRelease);
NFS_BIND_CODE(0x00663f40, nfs::attrib::RegisterBuffer);
NFS_DIAGNOSTIC_CODE(0x00663f40, nfs::attrib::RegisterBuffer);
NFS_BIND_CODE(0x00663fc0, nfs::attrib::UnregisterBuffer);
NFS_DIAGNOSTIC_CODE(0x00663fc0, nfs::attrib::UnregisterBuffer);
NFS_BIND_CODE(0x006641f0, nfs::attrib::UnregisterImage);
NFS_DIAGNOSTIC_CODE(0x006641f0, nfs::attrib::UnregisterImage);
NFS_BIND_CODE(0x00664670, nfs::attrib::FrontendUnload);
NFS_DIAGNOSTIC_CODE(0x00664670, nfs::attrib::FrontendUnload);
