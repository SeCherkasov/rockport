#include "game/memory/pools/platform_block_transfers.h"
#include "core/hook.h"

NFS_BIND_CODE(0x007f0df9, nfs::memory::PlatformBlockTransfers::Clear);
NFS_DIAGNOSTIC_CODE(0x007f0df9, nfs::memory::PlatformBlockTransfers::Clear);
NFS_BIND_CODE(0x007f0e0f, nfs::memory::PlatformBlockTransfers::Copy);
NFS_DIAGNOSTIC_CODE(0x007f0e0f, nfs::memory::PlatformBlockTransfers::Copy);
NFS_BIND_CODE(0x007f107b, nfs::memory::PlatformBlockTransfers::SelectFeatures);
NFS_DIAGNOSTIC_CODE(0x007f107b, nfs::memory::PlatformBlockTransfers::SelectFeatures);
NFS_BIND_CODE(0x007f10e8, nfs::memory::PlatformBlockTransfers::CopyScalar);
NFS_DIAGNOSTIC_CODE(0x007f10e8, nfs::memory::PlatformBlockTransfers::CopyScalar);
NFS_BIND_CODE(0x007f11e3, nfs::memory::PlatformBlockTransfers::FillScalar);
NFS_DIAGNOSTIC_CODE(0x007f11e3, nfs::memory::PlatformBlockTransfers::FillScalar);
