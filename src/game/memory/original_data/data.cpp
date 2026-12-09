// .data: memory.
//
// The original's .data, one definition per object of the `make
// globals` map, at the place the linker gives it: every object is in its
// own subsection `.odata$0x<address>`, which cmake/win32_layout.ld
// concatenates sorted by name, that is by the original's address, each
// aligned to four as the original laid them out. The symbol is the
// object's label: `nfs_data_N` resolves to it (tools/nfsre/datanames.py),
// and `make datasrc` compares the built executable with the original image
// object by object, a pointer by what it points at. `field_XX` has a type
// the original's own reads prove (tools/nfsre/datatypes.py); `unk_XX` is a
// word or byte nothing proves a type for. Only the self-boot executable
// builds this file: the ASI module reads the same bytes inside speed.exe.

#define NFS_COPY_DEFINITIONS
#include "game/memory/original_data/objects.h"

#include "game/memory/pools/platform_block_transfer_storage.h"
#include "game/memory/pools/platform_block_transfers.h"

namespace nfs::memory {

NFS_COPY_DATA(0x00907FA8)
constinit PlatformBlockTransferPair NFS_COPY_NAME(platformBlockTransferPair) = {
    &PlatformBlockTransfers::FillScalar, &PlatformBlockTransfers::CopyScalar
};
NFS_COPY_ALIAS(data_00907FA8, platformBlockTransferPair, 0x00);
NFS_COPY_ALIAS(data_00907FAC, platformBlockTransferPair, 0x04);

}  // namespace nfs::memory

namespace nfs::copy {

NFS_COPY_DATA(0x008ED3A8)
uint32_t NFS_COPY_NAME(data_008ED3A8) = 0x00000001u;

NFS_COPY_DATA(0x008ED3AC)
Data_008ED3AC NFS_COPY_NAME(data_008ED3AC) = {0x00019000u, 0x00000001u};

NFS_COPY_DATA(0x008ED3B4)
uint32_t NFS_COPY_NAME(data_008ED3B4) = 0xffffffffu;

using PersistentPoolAdjacentWords = std::uint32_t[2];
NFS_COPY_DATA(0x008ED3C4)
PersistentPoolAdjacentWords NFS_COPY_NAME(data_008ED3C4) = {0x00800000u, 0x7e800000u};

}  // namespace nfs::copy
