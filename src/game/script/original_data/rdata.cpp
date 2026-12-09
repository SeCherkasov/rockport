// .rdata: script.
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
#include "game/script/original_data/objects.h"

namespace nfs::copy {

NFS_COPY_RDATA(0x00894254)
const Rdata_00894254 NFS_COPY_NAME(rdata_00894254) = {"INCLUDESCRIPT:", {}};

NFS_COPY_RDATA(0x008943E8)
const Rdata_008943E8 NFS_COPY_NAME(rdata_008943E8) = {"line %d in %s", {}};

NFS_COPY_RDATA(0x008943F8)
const Rdata_008943F8 NFS_COPY_NAME(rdata_008943F8) =
    "Not enough arguments in %s\012";

NFS_COPY_RDATA(0x00894414)
const Rdata_00894414 NFS_COPY_NAME(rdata_00894414) = {
    "Expected a number but found %s in %s\012", {}
};

NFS_COPY_RDATA(0x0089443C)
const Rdata_0089443C NFS_COPY_NAME(rdata_0089443C) =
    "Parameter %d wouldn't fit into short in %s\012";

NFS_COPY_RDATA(0x00894498)
const Rdata_00894498 NFS_COPY_NAME(rdata_00894498) = {
    "Parameter %d wouldn't fit into char in %s\012", {}
};

NFS_COPY_RDATA(0x00894528)
const Rdata_00894528 NFS_COPY_NAME(rdata_00894528) = {
    "Too many nested INCLUDESCRIPT commands at %s\012", {}
};

}  // namespace nfs::copy
