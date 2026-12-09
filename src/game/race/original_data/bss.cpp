// Zero-filled .data: race.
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
#include "game/race/session/transfer_storage.h"
#include "game/race/events/race_restart_storage.h"
#include "game/race/original_data/objects.h"

namespace nfs::copy {

NFS_COPY_BSS(0x009B4584)
constinit OnlineSessionTransferTime NFS_COPY_NAME(onlineSessionTransferTime) = {};
NFS_COPY_ALIAS(bss_009B4584, onlineSessionTransferTime, 0);

NFS_COPY_BSS(0x0091CF28)
constinit RaceRestartFlag NFS_COPY_NAME(raceRestartFlag) = {};
NFS_COPY_ALIAS(bss_0091CF28, raceRestartFlag, 0);

NFS_COPY_BSS(0x0091DFC4)
Bss_0091DFC4 NFS_COPY_NAME(bss_0091DFC4) = {};

NFS_COPY_BSS(0x0091DFD0)
Bss_0091DFD0 NFS_COPY_NAME(bss_0091DFD0) = {};

NFS_COPY_BSS(0x0091DFE0)
Bss_0091DFE0 NFS_COPY_NAME(bss_0091DFE0) = {};

NFS_COPY_BSS(0x0091E018)
uint32_t NFS_COPY_NAME(bss_0091E018) = {};

NFS_COPY_BSS(0x0091E068)
Bss_0091E068 NFS_COPY_NAME(bss_0091E068) = {};
NFS_COPY_ALIAS(bss_0091E07C, bss_0091E068, 20);

NFS_COPY_BSS(0x0091E0B0)
float NFS_COPY_NAME(bss_0091E0B0) = {};

NFS_COPY_BSS(0x0091E0B4)
float NFS_COPY_NAME(bss_0091E0B4) = {};

NFS_COPY_BSS(0x0091E0B8)
uint32_t NFS_COPY_NAME(bss_0091E0B8) = {};

NFS_COPY_BSS(0x009B36E0)
uint32_t NFS_COPY_NAME(bss_009B36E0) = {};

}  // namespace nfs::copy
