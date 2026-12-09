// Zero-filled .data: thread.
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
#include "game/thread/original_data/objects.h"

namespace nfs::copy {

NFS_COPY_BSS(0x009BAC08)
NfsCodePtr NFS_COPY_NAME(bss_009BAC08) = {};

NFS_COPY_BSS(0x009BAC0C)
NfsCodePtr NFS_COPY_NAME(bss_009BAC0C) = {};

NFS_COPY_BSS(0x009C31B0)
uint32_t NFS_COPY_NAME(bss_009C31B0) = {};

NFS_COPY_BSS(0x009C31B4)
uint32_t NFS_COPY_NAME(bss_009C31B4) = {};

NFS_COPY_BSS(0x009C3618)
uint32_t NFS_COPY_NAME(bss_009C3618) = {};

NFS_COPY_BSS(0x009C361C)
uint32_t NFS_COPY_NAME(bss_009C361C) = {};

}  // namespace nfs::copy
