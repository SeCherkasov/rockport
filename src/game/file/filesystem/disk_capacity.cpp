#include "game/file/filesystem/disk_capacity.h"
#include "core/hook.h"
#include "platform/files.h"

namespace nfs::file {

// Native 0x85e1a0: preserve the four output addresses and their host order.
unsigned DiskCapacity::QueryDrive(unsigned drive, DiskCapacity* output) {
    char path[4];
    const char* root = nullptr;
    if (drive != 0) {
        if (drive > 26) return 0x57;
        path[0] = static_cast<char>(drive + 0x40u);
        path[1] = ':';
        path[2] = 0x5c;
        path[3] = 0;
        root = path;
    }
    if (platform::files::ClusterSpace(root, &output->sectorsPerCluster,
            &output->bytesPerSector, &output->freeClusters,
            &output->totalClusters) == 0) {
        return platform::files::LastError();
    }
    return 0;
}

}  // namespace nfs::file

NFS_BIND_CODE(0x0085e1a0, nfs::file::DiskCapacity::QueryDrive);
NFS_DIAGNOSTIC_CODE(0x0085e1a0, nfs::file::DiskCapacity::QueryDrive);
