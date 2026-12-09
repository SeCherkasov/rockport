// .rdata: thread.
//
// The original's .rdata, one definition per object of the `make
// globals` map, at the place the linker gives it: every object is in its
// own subsection `.ordata$0x<address>`, which cmake/win32_layout.ld
// concatenates sorted by name, that is by the original's address, each
// aligned to four as the original laid them out. The symbol is the
// object's label: `nfs_data_N` resolves to it (tools/nfsre/datanames.py),
// and `make datasrc` compares the built executable with the original image
// object by object, a pointer by what it points at. `field_XX` has a type
// the original's own reads prove (tools/nfsre/datatypes.py); `unk_XX` is a
// word or byte nothing proves a type for. Only the self-boot executable
// builds this file: the ASI module reads the same bytes inside speed.exe.

#define NFS_COPY_DEFINITIONS
#include "game/thread/processor_identity_text.h"
#include "game/thread/original_data/objects.h"

namespace nfs::thread {

NFS_COPY_RDATA(0x008B9214)
const AmdVendorText NFS_COPY_NAME(amdVendorText) = "AuthenticAMD";
NFS_COPY_ALIAS(rdata_008B9214, amdVendorText, 0);

NFS_COPY_RDATA(0x008C1F40)
const IntelVendorText NFS_COPY_NAME(intelVendorText) = "GenuineIntel";
NFS_COPY_ALIAS(rdata_008C1F40, intelVendorText, 0);

NFS_COPY_RDATA(0x008C1F98)
const PentiumFourText NFS_COPY_NAME(pentiumFourText) = "Pentium IV";
NFS_COPY_ALIAS(rdata_008C1F98, pentiumFourText, 0);

}  // namespace nfs::thread

namespace nfs::copy {


NFS_COPY_RDATA(0x008C1EE8)
const Rdata_008C1EE8 NFS_COPY_NAME(rdata_008C1EE8) = {"~MHz", {}};

NFS_COPY_RDATA(0x008C1EF0)
const Rdata_008C1EF0 NFS_COPY_NAME(rdata_008C1EF0) = {
    "HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0", {}
};

NFS_COPY_RDATA(0x008C1F20)
const Rdata_008C1F20 NFS_COPY_NAME(rdata_008C1F20) = {"CentaurHauls", {}};

NFS_COPY_RDATA(0x008C1F30)
const Rdata_008C1F30 NFS_COPY_NAME(rdata_008C1F30) = {"CyrixInstead", {}};

NFS_COPY_RDATA(0x008C1F50)
const Rdata_008C1F50 NFS_COPY_NAME(rdata_008C1F50) = "WinChip";

NFS_COPY_RDATA(0x008C1F58)
const Rdata_008C1F58 NFS_COPY_NAME(rdata_008C1F58) = {"Cyrix", {}};

NFS_COPY_RDATA(0x008C1F60)
const Rdata_008C1F60 NFS_COPY_NAME(rdata_008C1F60) = {"Athlon", {}};

NFS_COPY_RDATA(0x008C1F68)
const Rdata_008C1F68 NFS_COPY_NAME(rdata_008C1F68) = {"AthlonXP", {}};

NFS_COPY_RDATA(0x008C1F74)
const Rdata_008C1F74 NFS_COPY_NAME(rdata_008C1F74) = {"AthlonMP", {}};

NFS_COPY_RDATA(0x008C1F80)
const Rdata_008C1F80 NFS_COPY_NAME(rdata_008C1F80) = {"Pentium II", {}};

NFS_COPY_RDATA(0x008C1F8C)
const Rdata_008C1F8C NFS_COPY_NAME(rdata_008C1F8C) = "Pentium III";

NFS_COPY_RDATA(0x008C7AF0)
const Rdata_008C7AF0 NFS_COPY_NAME(rdata_008C7AF0) = {
    "threadex.c", {}, 0xffffffffu, {}
};

}  // namespace nfs::copy
