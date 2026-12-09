#include "game/file/archives/stream_pack_registry.h"
#include "core/hook.h"

namespace nfs::render {
void* NFS_THISCALL FindRecord_500bc0(void* self, unsigned key) {
    return file::StreamPackRegistry::FindEnabledRecordByKey(self, key);
}
}  // namespace nfs::render

NFS_BIND_CODE(0x00500bc0, nfs::render::FindRecord_500bc0);
NFS_DIAGNOSTIC_CODE(0x00500bc0, nfs::render::FindRecord_500bc0);
