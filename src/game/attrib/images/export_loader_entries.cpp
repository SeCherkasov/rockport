#include "game/attrib/images/export_loader.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::attrib {

void NFS_THISCALL Attrib_DatabaseLoadData(void*, ChunkImage* image, const unsigned*,
    const unsigned* key, const char*, void* data, unsigned) {
    AttributeExportLoader::LoadDatabase(image, key, data);
}

void NFS_THISCALL Attrib_ClassLoadData(void*, ChunkImage* image, const unsigned*,
    const unsigned* key, const char*, void* data, unsigned) {
    AttributeExportLoader::LoadClass(image, key, data);
}

void NFS_THISCALL Attrib_CollectionLoadData(void*, ChunkImage* image, const unsigned*,
    const unsigned* key, const char* name, void* data, unsigned) {
    AttributeExportLoader::LoadCollection(image, key, name, data);
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x0045ad50, nfs::attrib::Attrib_DatabaseLoadData);
NFS_DIAGNOSTIC_CODE(0x0045ad50, nfs::attrib::Attrib_DatabaseLoadData);
NFS_BIND_CODE(0x0045c170, nfs::attrib::Attrib_ClassLoadData);
NFS_DIAGNOSTIC_CODE(0x0045c170, nfs::attrib::Attrib_ClassLoadData);
NFS_BIND_CODE(0x004584f0, nfs::attrib::Attrib_CollectionLoadData);
NFS_DIAGNOSTIC_CODE(0x004584f0, nfs::attrib::Attrib_CollectionLoadData);
