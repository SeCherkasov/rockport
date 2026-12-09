// Zero-filled .data: text.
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
#include "game/text/original_data/objects.h"

namespace nfs::copy {

NFS_COPY_BSS(0x00982C18)
NfsPtr NFS_COPY_NAME(bss_00982C18) = {};

NFS_COPY_BSS(0x00982C2C)
Group_00982C2C NFS_COPY_NAME(group_00982C2C) = {};
NFS_COPY_ALIAS(bss_00982C2C, group_00982C2C, 0);
NFS_COPY_ALIAS(bss_00982C2D, group_00982C2C, 1);
NFS_COPY_ALIAS(bss_00982C2E, group_00982C2C, 2);
NFS_COPY_ALIAS(bss_00982C2F, group_00982C2C, 3);

NFS_COPY_BSS(0x00982C1C)
constinit uint32_t lineEditorLength __asm__("bss_00982C1C") = {};

NFS_COPY_BSS(0x00982C20)
constinit uint32_t lineEditorCaret __asm__("bss_00982C20") = {};

NFS_COPY_BSS(0x00982C24)
constinit uint32_t lineEditorActiveWord __asm__("bss_00982C24") = {};

NFS_COPY_BSS(0x00982C28)
constinit uint32_t lineEditorCapacity __asm__("bss_00982C28") = {};

}  // namespace nfs::copy
