#include "game/file/whole_file.h"
#include "core/hook.h"

namespace nfs::file {
void* Load_7f0250(int priority, void* request) {
    return WholeFile::Load(priority, *static_cast<WholeFileRequest*>(request));
}
void* Load_7f058d(int priority, void* request) {
    return WholeFile::LoadArchiveDirectory(priority, *static_cast<ArchiveHeaderRequest*>(request));
}
}
NFS_BIND_CODE(0x007f0250, nfs::file::Load_7f0250);
NFS_DIAGNOSTIC_CODE(0x007f0250, nfs::file::Load_7f0250);
NFS_BIND_CODE(0x007f058d, nfs::file::Load_7f058d);
NFS_DIAGNOSTIC_CODE(0x007f058d, nfs::file::Load_7f058d);
