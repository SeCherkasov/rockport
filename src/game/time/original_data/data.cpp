// .data: time.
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
#include "game/time/legacy_frame_limit.h"
#include "game/time/published_clock_ticks.h"
#include "game/time/original_data/objects.h"

namespace nfs::copy {

NFS_COPY_DATA(0x008F8300)
constinit float NFS_COPY_NAME(legacyFrameLimiterResetInterval) = 0.008333334f;
NFS_COPY_ALIAS(data_008F8300, legacyFrameLimiterResetInterval, 0);

NFS_COPY_BSS(0x00925990)
constinit float NFS_COPY_NAME(legacyFrameLimiterInterval) = {};
NFS_COPY_ALIAS(bss_00925990, legacyFrameLimiterInterval, 0);

// AdvanceRealTime at 0x0065c6d0 accumulates wall time in 0.25 ms units.
NFS_COPY_BSS(0x00925B14)
constinit int32_t NFS_COPY_NAME(publishedWallClockTicks) = {};
NFS_COPY_ALIAS(bss_00925B14, publishedWallClockTicks, 0);

// AdvanceRealTime accumulates these ticks with a wrapping 32-bit add.
NFS_COPY_DATA(0x008F82F4)
constinit int32_t NFS_COPY_NAME(realTimeTicks) = 1;
NFS_COPY_ALIAS(data_008F82F4, realTimeTicks, 0);


}  // namespace nfs::copy
