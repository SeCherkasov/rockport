// Zero-filled .data: init.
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
#include "game/init/original_data/track_transition_slot.h"
#include "game/init/original_data/objects.h"

namespace nfs::copy {

NFS_COPY_BSS(0x00982D28)
constinit TrackLoadTransitionFlag NFS_COPY_NAME(trackLoadTransitionFlag) = {};
NFS_COPY_ALIAS(bss_00982D28, trackLoadTransitionFlag, 0);

}  // namespace nfs::copy

namespace nfs::copy {

NFS_COPY_BSS(0x0091DD84)
uint32_t NFS_COPY_NAME(bss_0091DD84) = {};

NFS_COPY_BSS(0x0091E144)
uint32_t NFS_COPY_NAME(bss_0091E144) = {};

NFS_COPY_BSS(0x009203B8)
uint32_t NFS_COPY_NAME(bss_009203B8) = {};

NFS_COPY_BSS(0x009203BC)
Bss_009203BC NFS_COPY_NAME(bss_009203BC) = {};

NFS_COPY_BSS(0x0092040C)
uint32_t NFS_COPY_NAME(bss_0092040C) = {};

NFS_COPY_BSS(0x00920414)
uint32_t NFS_COPY_NAME(bss_00920414) = {};

NFS_COPY_BSS(0x00920418)
Bss_00920418 NFS_COPY_NAME(bss_00920418) = {};

NFS_COPY_BSS(0x00920424)
uint32_t NFS_COPY_NAME(bss_00920424) = {};

NFS_COPY_BSS(0x00920428)
uint32_t NFS_COPY_NAME(bss_00920428) = {};

NFS_COPY_BSS(0x00920430)
uint32_t NFS_COPY_NAME(bss_00920430) = {};

NFS_COPY_BSS(0x0092044C)
uint32_t NFS_COPY_NAME(bss_0092044C) = {};

NFS_COPY_BSS(0x00920458)
uint32_t NFS_COPY_NAME(bss_00920458) = {};

NFS_COPY_BSS(0x00920460)
uint32_t NFS_COPY_NAME(bss_00920460) = {};

NFS_COPY_BSS(0x00920E38)
Bss_00920E38 NFS_COPY_NAME(bss_00920E38) = {};

NFS_COPY_BSS(0x00920E40)
Bss_00920E40 NFS_COPY_NAME(bss_00920E40) = {};

NFS_COPY_BSS(0x00925828)
uint32_t NFS_COPY_NAME(bss_00925828) = {};

NFS_COPY_BSS(0x0092582C)
uint32_t NFS_COPY_NAME(bss_0092582C) = {};

NFS_COPY_BSS(0x00925830)
uint32_t NFS_COPY_NAME(bss_00925830) = {};

NFS_COPY_BSS(0x00925834)
Bss_00925834 NFS_COPY_NAME(bss_00925834) = {};

NFS_COPY_BSS(0x009258A0)
NfsPtr NFS_COPY_NAME(bss_009258A0) = {};

NFS_COPY_BSS(0x00925964)
float NFS_COPY_NAME(bss_00925964) = {};

NFS_COPY_BSS(0x00925F40)
Bss_00925F40 NFS_COPY_NAME(bss_00925F40) = {};

NFS_COPY_BSS(0x00926018)
uint32_t NFS_COPY_NAME(bss_00926018) = {};

NFS_COPY_BSS(0x0092601C)
Bss_0092601C NFS_COPY_NAME(bss_0092601C) = {};

NFS_COPY_BSS(0x0092607C)
uint32_t NFS_COPY_NAME(bss_0092607C) = {};

NFS_COPY_BSS(0x00926118)
Bss_00926118 NFS_COPY_NAME(bss_00926118) = {};

NFS_COPY_BSS(0x009883A4)
Bss_009883A4 NFS_COPY_NAME(bss_009883A4) = {};

NFS_COPY_BSS(0x009B0988)
float NFS_COPY_NAME(bss_009B0988) = {};

NFS_COPY_BSS(0x009B4128)
Bss_009B4128 NFS_COPY_NAME(bss_009B4128) = {};

NFS_COPY_BSS(0x009B4170)
uint32_t NFS_COPY_NAME(bss_009B4170) = {};

NFS_COPY_BSS(0x009B4178)
uint32_t NFS_COPY_NAME(bss_009B4178) = {};

NFS_COPY_BSS(0x009B4180)
Bss_009B4180 NFS_COPY_NAME(bss_009B4180) = {};

}  // namespace nfs::copy
