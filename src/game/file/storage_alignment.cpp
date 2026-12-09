#include "game/file/storage_alignment.h"
#include "core/hook.h"

namespace nfs::file {
unsigned StorageAlignment::RoundUp(unsigned value, unsigned alignment) {
    const unsigned mask = alignment - 1u;
    return (value + mask) & ~mask;
}
}  // namespace nfs::file

NFS_BIND_CODE(0x007ecf72, nfs::file::StorageAlignment::RoundUp);
NFS_DIAGNOSTIC_CODE(0x007ecf72, nfs::file::StorageAlignment::RoundUp);
