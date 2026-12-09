// .rdata: expr.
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
#include "game/expr/original_data/objects.h"

namespace nfs::copy {

NFS_COPY_RDATA(0x008A3560)
const Rdata_008A3560 NFS_COPY_NAME(rdata_008A3560) = "hypot3d";

NFS_COPY_RDATA(0x008A3568)
const Rdata_008A3568 NFS_COPY_NAME(rdata_008A3568) = {"hypot", {}};

NFS_COPY_RDATA(0x008A3570)
const Rdata_008A3570 NFS_COPY_NAME(rdata_008A3570) = {"round", {}};

NFS_COPY_RDATA(0x008A3578)
const Rdata_008A3578 NFS_COPY_NAME(rdata_008A3578) = {"floor", {}, 0x00736261u};

NFS_COPY_RDATA(0x008A3584)
const Rdata_008A3584 NFS_COPY_NAME(rdata_008A3584) = {"ceil", {}};

NFS_COPY_RDATA(0x008A358C)
const Rdata_008A358C NFS_COPY_NAME(rdata_008A358C) = {
    "sqrt", {}, 0x00776f70u, 0x00646f6du
};

NFS_COPY_RDATA(0x008A359C)
const Rdata_008A359C NFS_COPY_NAME(rdata_008A359C) = {
    "log10", {}, 0x00676f6cu, 0x00707865u
};

NFS_COPY_RDATA(0x008A35AC)
const Rdata_008A35AC NFS_COPY_NAME(rdata_008A35AC) = {"tanh", {}};

NFS_COPY_RDATA(0x008A35B4)
const Rdata_008A35B4 NFS_COPY_NAME(rdata_008A35B4) = {"cosh", {}};

NFS_COPY_RDATA(0x008A35BC)
const Rdata_008A35BC NFS_COPY_NAME(rdata_008A35BC) = {"sinh", {}};

NFS_COPY_RDATA(0x008A35C4)
const Rdata_008A35C4 NFS_COPY_NAME(rdata_008A35C4) = {"atan2", {}};

NFS_COPY_RDATA(0x008A35CC)
const Rdata_008A35CC NFS_COPY_NAME(rdata_008A35CC) = {"atan", {}};

NFS_COPY_RDATA(0x008A35D4)
const Rdata_008A35D4 NFS_COPY_NAME(rdata_008A35D4) = {"acos", {}};

NFS_COPY_RDATA(0x008A35DC)
const Rdata_008A35DC NFS_COPY_NAME(rdata_008A35DC) = {
    "asin", {}, 0x006e6174u, 0x00736f63u, 0x006e6973u,
    {0x40490fdbu, 0x40c90fdbu, 0x3e22f983u, 0x358637bdu, 0x40490fdbu}, {},
    0x38d1b717u
};

}  // namespace nfs::copy
