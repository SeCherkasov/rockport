#include "game/race/icons/world_icon_assets.h"
// .data: race.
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
#include "game/race/original_data/objects.h"

namespace nfs::copy {

NFS_COPY_REF(rdata_008A3628);
NFS_COPY_REF(rdata_008A3634);
NFS_COPY_REF(rdata_008A3640);
NFS_COPY_REF(rdata_008A3648);
NFS_COPY_REF(rdata_008A3650);

NFS_COPY_DATA(0x008F59D0)
Data_008F59D0 NFS_COPY_NAME(data_008F59D0) = {
    {
        rdata_008A3650_ref, rdata_008A3648_ref, rdata_008A3640_ref,
        rdata_008A3634_ref, rdata_008A3628_ref + 0x4
    },
    {
        0x00800000u, 0x7e800000u, 0x00000000u, 0x69241641u, 0x00000000u,
        0x00000002u, 0x00000016u, 0x00000017u, 0x00000018u, 0x00000000u,
        0x00000005u, 0x00000001u, 0x00000000u, 0x00000001u, 0x00000000u,
        0x00000001u, 0x00000001u, 0x00000002u, 0x00000003u, 0x00000004u,
        0x00000005u, 0x00000006u, 0x00000007u, 0x00000008u, 0x00000000u,
        0x73872468u
    },
    0x00000005u
};

NFS_COPY_DATA(0x008F5B30)
Data_008F5B30 NFS_COPY_NAME(data_008F5B30) = {
    0.061036088f,
    {
        0x418311ecu, 0x3df0f0f1u, 0x41080000u, 0x3c480640u, 0x42a3d1ecu,
        0x3bfa00fau, 0x430311ecu
    }
};

NFS_COPY_DATA(0x008F5B50)
Data_008F5B50 NFS_COPY_NAME(data_008F5B50) = {0.015259022f, 0x428311ecu};

}  // namespace nfs::copy

namespace {
}  // namespace

namespace nfs::race {
extern const unsigned worldBountyDivisorSeed __asm__("worldBountyDivisorSeed");
NFS_COPY_ALIAS(worldBountyDivisorSeed, data_008F59D0, 0x7c);

NFS_COPY_DATA(0x008F5A50)
constinit WorldIconAssets NFS_COPY_NAME(worldIconAssets) = {
    &worldBountyDivisorSeed,
    0u,
    {
        {0u, 0x00000000u, 0x00000000u},
        {0x00000001u, 0x9e535570u, 0xe1eb3b0fu},
        {0x00000002u, 0x3a583ca3u, 0x3ccb52c5u},
        {0x00000003u, 0xc8e0972eu, 0xc0087531u},
        {0x00000004u, 0x734a6a5eu, 0xb8e326bfu},
        {0x00000005u, 0xca67b527u, 0x5a4699bfu},
        {0x00000006u, 0x3232e2f8u, 0x60bb33ecu},
        {0x00000007u, 0x4c471d8eu, 0x8a2709beu},
        {0x00000008u, 0x9e3223d3u, 0x6d018122u},
        {0x00000009u, 0x85c25e95u, 0xbe1ef064u},
        {0x0000000au, 0x868c2e14u, 0x6699d23du},
        {0x0000000bu, 0xd2592f60u, 0xf9f71422u},
        {0x0000000cu, 0x00000000u, 0x7546c031u},
        {0x0000000du, 0xc1fd605bu, 0x60bb33ecu},
        {0x0000000eu, 0xc1fd605bu, 0x60bb33ecu},
        {0x0000000fu, 0x00000000u, 0x00000000u},
        {0x00000010u, 0x738b1f9bu, 0x00000000u},
    },
    {0x00800000u, 0x7e800000u, 0x3c000000u}
};

}  // namespace nfs::race
