// .data: lua.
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
#include "game/lua/original_data/objects.h"

namespace nfs::copy {

NFS_COPY_REF(rdata_008B8188);
NFS_COPY_REF(rdata_008B8190);
NFS_COPY_REF(rdata_008B819C);
NFS_COPY_REF(rdata_008B81A4);

NFS_COPY_DATA(0x008F5D74)
uint32_t NFS_COPY_NAME(data_008F5D74) = 0xffffff7eu;

NFS_COPY_DATA(0x008F5E80)
Data_008F5E80 NFS_COPY_NAME(data_008F5E80) = {
    0x00800000u, 0x7e800000u, 0x3c000000u, 0x3d7a00fau, 0x418311ecu,
    0x3df0f0f1u, 0x41080000u, 0x3c480640u, 0x42a3d1ecu, 0x3bfa00fau,
    0x430311ecu, 0x3c7a00fau, 0x428311ecu, 0x00000000u, 0x01010000u,
    0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x3f800000u,
    0x3f800000u, 0xc0966666u, 0x00000000u, 0x3fcccccdu, 0xc0966666u,
    0x00000000u, 0x3fcccccdu, 0x00000000u, 0x00000000u, 0x00000000u,
    0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
    0x41c00000u, 0x41c00000u, 0x3f000000u, 0x3f000000u, 0x00000000u,
    0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
    0x00002525u, 0x00006464u, 0x00000000u
};

}  // namespace nfs::copy
