// .rdata: egami.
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
#include "game/egami/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::copy {

NFS_COPY_RDATA(0x008C1548)
const Rdata_008C1548 NFS_COPY_NAME(rdata_008C1548) = {
    {
        0x10080400u, 0x00102018u, 0x01010101u, 0x02020202u, 0x10080804u,
        0x00201010u, 0x00100804u, 0x0004000cu, 0x00182010u, 0x00000000u,
        0x00201000u, 0x18201020u, 0x20101010u, 0x00000000u, 0x00001020u,
        0x00000000u, 0x18100820u
    },
    {},
    {
        0x10100804u, 0x00201810u, 0x00080804u, 0x10181008u, 0x00200010u,
        0x0000100cu
    },
    {}, {0x08040410u, 0x18102000u, 0x01010101u, 0x01010101u, 0x00000001u}, {}
};

NFS_COPY_RDATA(0x008C1898)
const Rdata_008C1898 NFS_COPY_NAME(rdata_008C1898) = {
    "Created Clut Element", {}
};

NFS_COPY_RDATA(0x008C18E8)
const Rdata_008C18E8 NFS_COPY_NAME(rdata_008C18E8) = "Created Cip Element";

NFS_COPY_RDATA(0x008C18FC)
const Rdata_008C18FC NFS_COPY_NAME(rdata_008C18FC) = {
    "Created HotSpots Element", {}
};

NFS_COPY_RDATA(0x008C1918)
const Rdata_008C1918 NFS_COPY_NAME(rdata_008C1918) = {"EAGL%d", {}};

NFS_COPY_RDATA(0x008C1920)
const Rdata_008C1920 NFS_COPY_NAME(rdata_008C1920) = "Created Comment Element";

NFS_COPY_RDATA(0x008C1A60)
const Rdata_008C1A60 NFS_COPY_NAME(rdata_008C1A60) = {
    "TexelType::DepthToTextureType - SPECIFIED TEXTURE DEPTH 0x%x NOT SUPPORTED ON THIS PLATFORM\012",
    {}
};

NFS_COPY_RDATA(0x008C1AC0)
const Rdata_008C1AC0 NFS_COPY_NAME(rdata_008C1AC0) = {
    "TexelType::DepthToClutType - SPECIFIED CLUT DEPTH 0x%x NOT SUPPORTED ON THIS PLATFORM\012",
    {},
    {
        0x10080400u, 0x00102018u, 0x01010101u, 0x02020202u, 0x10080804u,
        0x00201010u, 0x00100804u, 0x0004000cu, 0x00182010u, 0x00000000u,
        0x00201000u, 0x18201020u, 0x20101010u, 0x00000000u, 0x00001020u,
        0x00000000u, 0x18100820u
    },
    {},
    {
        0x10100804u, 0x00201810u, 0x00080804u, 0x10181008u, 0x00200010u,
        0x0000100cu
    },
    {}, {0x08040410u, 0x18102000u, 0x01010101u, 0x01010101u, 0x00000001u}, {}
};

NFS_COPY_RDATA(0x008C1C18)
const Rdata_008C1C18 NFS_COPY_NAME(rdata_008C1C18) = {
    "cloned texture element", {}
};

NFS_COPY_RDATA(0x008C1C68)
const Rdata_008C1C68 NFS_COPY_NAME(rdata_008C1C68) = "cloned clut element";

NFS_COPY_RDATA(0x008C1C7C)
const Rdata_008C1C7C NFS_COPY_NAME(rdata_008C1C7C) = "cloned clip element";

NFS_COPY_RDATA(0x008C1C90)
const Rdata_008C1C90 NFS_COPY_NAME(rdata_008C1C90) = {
    "cloned hot spots element", {}
};

NFS_COPY_RDATA(0x008C1CAC)
const Rdata_008C1CAC NFS_COPY_NAME(rdata_008C1CAC) = "cloned eagl element";

NFS_COPY_RDATA(0x008C1CC0)
const Rdata_008C1CC0 NFS_COPY_NAME(rdata_008C1CC0) = {
    "cloned comment element", {}
};

NFS_COPY_RDATA(0x008C1C30)
const Rdata_008C1C30 NFS_COPY_NAME(rdata_008C1C30) = {
    "D:\\env\\egami\\realgraph\\6\\source\\shape\\cmn\\shpclone.cpp", {}
};

NFS_COPY_RDATA(0x008C1950)
const Rdata_008C1950 NFS_COPY_NAME(rdata_008C1950) = {"Created Shape", {}};

NFS_COPY_RDATA(0x008C18B0)
const Rdata_008C18B0 NFS_COPY_NAME(rdata_008C18B0) =
    "D:\\env\\egami\\realgraph\\6\\source\\shape\\cmn\\shpcreate.cpp";

}  // namespace nfs::copy
