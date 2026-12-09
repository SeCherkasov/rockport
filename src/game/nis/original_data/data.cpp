// .data: nis.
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
#include "game/nis/original_data/objects.h"

namespace nfs::copy {

NFS_COPY_REF(rdata_0089896C);
NFS_COPY_REF(rdata_008B0EA0);
NFS_COPY_REF(rdata_008B0EB0);
NFS_COPY_REF(rdata_008B107C);
NFS_COPY_REF(rdata_008B10B8);
NFS_COPY_REF(rdata_008B1100);
NFS_COPY_REF(rdata_008B111C);
NFS_COPY_REF(rdata_008B1138);
NFS_COPY_REF(rdata_008B1154);
NFS_COPY_REF(rdata_008B1170);
NFS_COPY_REF(rdata_008B118C);
NFS_COPY_REF(rdata_008B11A8);
NFS_COPY_REF(rdata_008B11C0);
NFS_COPY_REF(rdata_008B11EC);
NFS_COPY_REF(rdata_008B120C);
NFS_COPY_REF(rdata_008B122C);
NFS_COPY_REF(rdata_008B1248);
NFS_COPY_REF(rdata_008B1268);
NFS_COPY_REF(rdata_008B1284);
NFS_COPY_REF(rdata_008B12A0);
NFS_COPY_REF(rdata_008B12BC);
NFS_COPY_REF(rdata_008B12DC);
NFS_COPY_REF(rdata_008B12F8);
NFS_COPY_REF(rdata_008B1318);
NFS_COPY_REF(rdata_008B1338);
NFS_COPY_REF(rdata_008B1354);
NFS_COPY_REF(rdata_008B136C);
NFS_COPY_REF(rdata_008B1388);
NFS_COPY_REF(rdata_008B13BC);
NFS_COPY_REF(rdata_008B13D8);
NFS_COPY_REF(rdata_008B13F4);
NFS_COPY_REF(rdata_008B1414);
NFS_COPY_REF(rdata_008B1430);
NFS_COPY_REF(rdata_008B1464);
NFS_COPY_REF(rdata_008B14B4);
NFS_COPY_REF(rdata_008B14D0);
NFS_COPY_REF(rdata_008B156C);
NFS_COPY_REF(rdata_008B1588);
NFS_COPY_REF(rdata_008B15A4);
NFS_COPY_REF(rdata_008B15C0);
NFS_COPY_REF(rdata_008B1650);
NFS_COPY_REF(rdata_008B1690);
NFS_COPY_REF(rdata_008B16B0);
NFS_COPY_REF(rdata_008B16CC);
NFS_COPY_REF(rdata_008B16EC);
NFS_COPY_REF(rdata_008B172C);
NFS_COPY_REF(rdata_008B1744);
NFS_COPY_REF(rdata_008B1754);
NFS_COPY_REF(rdata_008B176C);
NFS_COPY_REF(rdata_008B1784);
NFS_COPY_REF(rdata_008B1798);
NFS_COPY_REF(rdata_008B17B4);
NFS_COPY_REF(rdata_008B17CC);
NFS_COPY_REF(rdata_008B17EC);
NFS_COPY_REF(rdata_008B18DC);
NFS_COPY_REF(rdata_008B18FC);
NFS_COPY_REF(rdata_008B1918);
NFS_COPY_REF(rdata_008B1950);
NFS_COPY_REF(rdata_008B1A1C);
NFS_COPY_REF(rdata_008B1A34);
NFS_COPY_REF(rdata_008B1A8C);
NFS_COPY_REF(rdata_008B1ABC);
NFS_COPY_REF(rdata_008B1B2C);
NFS_COPY_REF(rdata_008B1B3C);
NFS_COPY_REF(rdata_008B1B80);
NFS_COPY_REF(rdata_008B1BAC);
NFS_COPY_REF(rdata_008B1BC8);
NFS_COPY_REF(rdata_008B1BF8);
NFS_COPY_REF(rdata_008B1C20);
NFS_COPY_REF(rdata_008B1C38);
NFS_COPY_REF(rdata_008B1C88);
NFS_COPY_REF(rdata_008B1C9C);
NFS_COPY_REF(rdata_008B1CB0);

NFS_COPY_DATA(0x00901B20)
NfsPtr NFS_COPY_NAME(data_00901B20) = rdata_0089896C_ref;

NFS_COPY_DATA(0x0090DA70)
uint32_t NFS_COPY_NAME(data_0090DA70) = 0x00000000u;

}  // namespace nfs::copy
