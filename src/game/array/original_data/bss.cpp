// Zero-filled .data: array.
//
// The original's zero-filled tail of .data, one definition per object of the `make
// globals` map, at the place the linker gives it: every object is in its
// own subsection `.obss$0x<address>`, which cmake/win32_layout.ld
// concatenates sorted by name, that is by the original's address, each
// aligned to four as the original laid them out. The symbol is the
// object's label: `nfs_data_N` resolves to it (tools/nfsre/datanames.py),
// and `make datasrc` compares the built executable with the original image
// object by object, a pointer by what it points at. `field_XX` has a type
// the original's own reads prove (tools/nfsre/datatypes.py); `unk_XX` is a
// word or byte nothing proves a type for. Only the self-boot executable
// builds this file: the ASI module reads the same bytes inside speed.exe.

#define NFS_COPY_DEFINITIONS
#include "game/array/original_data/objects.h"
#include "game/array/original_data/impact_object_registry.h"

namespace nfs::copy {

NFS_COPY_BSS(0x0092C680)
constinit uint32_t NFS_COPY_NAME(bss_0092C680) = {};

NFS_COPY_BSS(0x00911314)
Bss_00911314 NFS_COPY_NAME(bss_00911314) = {};

NFS_COPY_BSS(0x00913ED0)
Bss_00913ED0 NFS_COPY_NAME(bss_00913ED0) = {};

NFS_COPY_BSS(0x00920468)
uint32_t NFS_COPY_NAME(bss_00920468) = {};

NFS_COPY_BSS(0x0092C684)
uint32_t NFS_COPY_NAME(bss_0092C684) = {};

NFS_COPY_BSS(0x0092C688)
uint32_t NFS_COPY_NAME(bss_0092C688) = {};

NFS_COPY_BSS(0x0092C68C)
Bss_0092C68C NFS_COPY_NAME(bss_0092C68C) = {};

NFS_COPY_BSS(0x0092D368)
Bss_0092D368 NFS_COPY_NAME(bss_0092D368) = {};

NFS_COPY_BSS(0x0092D5F8)
Bss_0092D5F8 NFS_COPY_NAME(bss_0092D5F8) = {};

NFS_COPY_BSS(0x0092FE50)
Bss_0092FE50 NFS_COPY_NAME(bss_0092FE50) = {};

NFS_COPY_BSS(0x0092C8F8)
constinit ImpactObjectRegistryStorage NFS_COPY_NAME(impactObjectRegistry) = {};
NFS_COPY_ALIAS(bss_0092C8F8, impactObjectRegistry, 0);

}  // namespace nfs::copy
