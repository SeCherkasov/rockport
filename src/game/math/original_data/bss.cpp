// Zero-filled .data: math.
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
#include "core/original_data/shared/objects.h"
#include "game/math/original_data/objects.h"

namespace nfs::copy {

NFS_COPY_BSS(0x00911190)
Bss_00911190 NFS_COPY_NAME(bss_00911190) = {};

NFS_COPY_BSS(0x00911234)
uint32_t NFS_COPY_NAME(bss_00911234) = {};

NFS_COPY_BSS(0x00911270)
Bss_00911270 NFS_COPY_NAME(bss_00911270) = {};

NFS_COPY_BSS(0x00911280)
Bss_00911280 NFS_COPY_NAME(bss_00911280) = {};

NFS_COPY_BSS(0x009117FC)
float NFS_COPY_NAME(bss_009117FC) = {};

NFS_COPY_BSS(0x0091C194)
float NFS_COPY_NAME(bss_0091C194) = {};

NFS_COPY_BSS(0x0091C198)
float NFS_COPY_NAME(bss_0091C198) = {};

NFS_COPY_BSS(0x0091C19C)
float NFS_COPY_NAME(bss_0091C19C) = {};

NFS_COPY_BSS(0x0091CF0C)
Bss_0091CF0C NFS_COPY_NAME(bss_0091CF0C) = {};

NFS_COPY_BSS(0x0091DD50)
float NFS_COPY_NAME(bss_0091DD50) = {};

NFS_COPY_BSS(0x0091DD54)
Bss_0091DD54 NFS_COPY_NAME(bss_0091DD54) = {};

NFS_COPY_BSS(0x00925960)
float NFS_COPY_NAME(bss_00925960) = {};

NFS_COPY_BSS(0x00925B10)
float NFS_COPY_NAME(bss_00925B10) = {};

NFS_COPY_BSS(0x00925E68)
float NFS_COPY_NAME(bss_00925E68) = {};

NFS_COPY_BSS(0x00925E6C)
float NFS_COPY_NAME(bss_00925E6C) = {};

NFS_COPY_BSS(0x00925F38)
Bss_00925F38 NFS_COPY_NAME(bss_00925F38) = {};

NFS_COPY_BSS(0x00926000)
float NFS_COPY_NAME(bss_00926000) = {};

NFS_COPY_BSS(0x00926004)
float NFS_COPY_NAME(bss_00926004) = {};

NFS_COPY_BSS(0x00926008)
Bss_00926008 NFS_COPY_NAME(bss_00926008) = {};

NFS_COPY_BSS(0x00926010)
uint32_t NFS_COPY_NAME(bss_00926010) = {};

NFS_COPY_BSS(0x00926120)
uint32_t NFS_COPY_NAME(bss_00926120) = {};

NFS_COPY_BSS(0x009377F4)
float NFS_COPY_NAME(bss_009377F4) = {};

NFS_COPY_BSS(0x009377F8)
float NFS_COPY_NAME(bss_009377F8) = {};

NFS_COPY_BSS(0x00938298)
float NFS_COPY_NAME(bss_00938298) = {};

NFS_COPY_BSS(0x00982C70)
Bss_00982C70 NFS_COPY_NAME(bss_00982C70) = {};

NFS_COPY_BSS(0x00988544)
float NFS_COPY_NAME(bss_00988544) = {};

NFS_COPY_BSS(0x00988EF4)
float NFS_COPY_NAME(bss_00988EF4) = {};

NFS_COPY_BSS(0x00988EF8)
Bss_00988EF8 NFS_COPY_NAME(bss_00988EF8) = {};

NFS_COPY_BSS(0x00993EFC)
uint32_t NFS_COPY_NAME(bss_00993EFC) = {};

NFS_COPY_BSS(0x00993F00)
uint32_t NFS_COPY_NAME(bss_00993F00) = {};

NFS_COPY_BSS(0x00993F04)
uint32_t NFS_COPY_NAME(bss_00993F04) = {};

struct ScreenProjectionPoint {
    uint32_t xWord;
    float y;
    float z;
    unsigned char unk_0c[4];
};
static_assert(offsetof(ScreenProjectionPoint, xWord) == 0);
static_assert(offsetof(ScreenProjectionPoint, y) == 0x04);
static_assert(offsetof(ScreenProjectionPoint, z) == 0x08);
static_assert(offsetof(ScreenProjectionPoint, unk_0c) == 0x0c);
static_assert(sizeof(ScreenProjectionPoint) == 0x10);

NFS_COPY_BSS(0x009B3540)
constinit ScreenProjectionPoint NFS_COPY_NAME(screenProjectionPoint){};

NFS_COPY_ALIAS(bss_009B3540, screenProjectionPoint, 0x00);
NFS_COPY_ALIAS(bss_009B3544, screenProjectionPoint, 0x04);
NFS_COPY_ALIAS(bss_009B3548, screenProjectionPoint, 0x08);

NFS_COPY_BSS(0x009B378C)
float NFS_COPY_NAME(bss_009B378C) = {};

NFS_COPY_BSS(0x009B3950)
float NFS_COPY_NAME(bss_009B3950) = {};

NFS_COPY_BSS(0x009B3B84)
Bss_009B3B84 NFS_COPY_NAME(bss_009B3B84) = {};

NFS_COPY_BSS(0x009B3BC0)
Bss_009B3BC0 NFS_COPY_NAME(bss_009B3BC0) = {};

}  // namespace nfs::copy
