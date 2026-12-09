#include "game/attrib/database/cache.h"

#include "core/hook.h"

namespace nfs::attrib {

ChunkImage* ChunkImageCreate(const char* name, void* data, unsigned size) {
    return ChunkImage::Load(name, data, size);
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00664010, nfs::attrib::ChunkImageCreate);
NFS_DIAGNOSTIC_CODE(0x00664010, nfs::attrib::ChunkImageCreate);
