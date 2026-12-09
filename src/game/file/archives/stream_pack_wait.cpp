#include "game/file/archives/stream_pack_registry.h"
#include "game/file/archives/stream_pack_loader_state.h"
#include "game/file/archives/resource_file.h"
#include "core/hook.h"
#include "game/file/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::file {

unsigned THREAD_yield(unsigned milliseconds);

int NFS_THISCALL StreamPackRegistry::WaitForName(void* self, const char* name) {
    while (StreamPackLoaderState::IsLoading(self, name) != 0) {
        THREAD_yield(8u);
        ResourceLoading::Service();
    }
    // Both native wait entries leave the terminating IsLoading result in EAX.
    return 0;
}
int StreamPackRegistry::WaitForSolidName(const char* name) {
    return WaitForName(StreamPackLoaderState::Solid(), name);
}
}  // namespace nfs::file

NFS_BIND_CODE(0x005011a0, nfs::file::StreamPackRegistry::WaitForName);
NFS_DIAGNOSTIC_CODE(0x005011a0, nfs::file::StreamPackRegistry::WaitForName);
NFS_BIND_CODE(0x00501820, nfs::file::StreamPackRegistry::WaitForSolidName);
NFS_DIAGNOSTIC_CODE(0x00501820, nfs::file::StreamPackRegistry::WaitForSolidName);
