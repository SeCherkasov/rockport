// .data: attrib.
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
#include "game/attrib/original_data/objects.h"
#include "game/attrib/database/current_database.h"
#include "game/attrib/keys/behaviour_maker_registry.h"
#include "game/attrib/vehicle/junkman_slot_table.h"

namespace nfs::copy {

NFS_COPY_REF(rdata_008A7984);
NFS_COPY_REF(rdata_008A7B40);
NFS_COPY_REF(rdata_00890978);
NFS_COPY_REF(copsDamagedStatName);
NFS_COPY_REF(rdata_00890FD4);
NFS_COPY_REF(rdata_00891120);
NFS_COPY_REF(rdata_00892B7C);
NFS_COPY_REF(rdata_00892B98);
NFS_COPY_REF(rdata_00892FE8);
NFS_COPY_REF(rdata_0089D5A0);
NFS_COPY_REF(rdata_0089D5BC);
NFS_COPY_REF(rdata_0089D608);

NFS_COPY_DATA(0x008EB200)
Data_008EB200 NFS_COPY_NAME(data_008EB200) = {
    0.5f, {0x3e800000u, 0x3f800000u}
};

// The last sample at 0x008EB23C spans both fields of this storage object.
NFS_COPY_DATA(0x008EB22C)
Group_008EB22C NFS_COPY_NAME(group_008EB22C) = {
    {
        {0x3f800000u, 0x3faa3d71u, 0x3fd47ae1u, 0x40000000u},
        {0xec, 0x51, 0xb8}
    },
    {
        ">fff\?", {0x00, 0xf0, 0x41},
        {
            0x42c80000u, 0x41f00000u, 0x42c80000u, 0x00000000u, 0x40000000u,
            0x40400000u, 0x40800000u, 0x40a00000u, 0x3f800000u, 0x40a00000u,
            0x41200000u, 0x41700000u, 0x41a00000u, 0x42480000u, 0x42700000u,
            0x41000000u, 0x42200000u
        }
    }
};
NFS_COPY_ALIAS(data_008EB22C, group_008EB22C, 0);
NFS_COPY_ALIAS(data_008EB23F, group_008EB22C, 19);

NFS_COPY_DATA(0x008EE6B0)
float NFS_COPY_NAME(data_008EE6B0) = 200.0f;

NFS_COPY_DATA(0x008EE6B4)
float NFS_COPY_NAME(data_008EE6B4) = 81.0f;

NFS_COPY_DATA(0x008EEB08)
float NFS_COPY_NAME(data_008EEB08) = 0.0f;

NFS_COPY_DATA(0x008EEB0C)
float NFS_COPY_NAME(data_008EEB0C) = 1023.0f;

NFS_COPY_DATA(0x008EEB10)
float NFS_COPY_NAME(data_008EEB10) = 0.0f;

NFS_COPY_DATA(0x008EEB14)
float NFS_COPY_NAME(data_008EEB14) = 0.0f;

NFS_COPY_DATA(0x008EEB18)
float NFS_COPY_NAME(data_008EEB18) = 0.0f;

NFS_COPY_DATA(0x008EEB1C)
float NFS_COPY_NAME(data_008EEB1C) = 0.0f;

NFS_COPY_DATA(0x008EEB20)
Data_008EEB20 NFS_COPY_NAME(data_008EEB20) = {0x00, {}};

NFS_COPY_DATA(0x008F2930)
Data_008F2930 NFS_COPY_NAME(data_008F2930) = {
    0x8d746d76u, 0x9e6479bbu, 0x714029c7u, 0xbe3a6688u, 0xb14a52d9u,
    0x82a192acu, 0xcf9bcf6du, 0x1c960c2eu, 0x699048efu, 0xb68a85b0u,
    0x0384c271u, 0x5bf61d64u, 0xa8f05a25u, 0xf5ea96e6u, 0x2d28ae86u,
    0x5799147du, 0x0dc48493u, 0x64d7f1b3u, 0x18175a42u, 0x7e6d33fbu,
    0x513709c6u, 0x4de1ba72u, 0x9e032908u, 0xee7e9eb4u, 0xfbbc7865u,
    0x07357b3eu, 0x09b91e28u, 0x8ff200bbu, 0x86da72e6u, 0x84f74406u,
    0xcd453ec6u, 0x8aa12c5fu, 0xee40ab9bu, 0xa96f524cu, 0xad79e36du,
    0xb184748eu, 0x8176e13fu, 0x85817260u, 0x90d50074u, 0xc55cfa87u,
    0xc9678ba8u, 0xcd721cc9u, 0xd17cadeau, 0xd5873f0bu, 0x39c0c600u,
    0xea4db8ebu, 0x23985727u, 0x00800000u, 0x7e800000u, 0x00000000u,
    0x00000000u, 0x00000000u, 0x00000000u, 0xbfa00000u, 0xc0a00000u,
    0x00000000u, 0xc0a00000u, 0xbf800000u, 0x00000000u, 0x00000000u,
    0x40a00000u, 0xbfe66666u
};

NFS_COPY_DATA(0x008F5C50)
Data_008F5C50 NFS_COPY_NAME(data_008F5C50) = {
    0xbb61c9e5u,
    {
        0xa7bccf63u, 0x5f91f83du, 0x3c779b79u, 0x7fcb7abau, 0xff4fe4b0u,
        0xbb61c9e5u, 0xa7bccf63u
    }
};

NFS_COPY_DATA(0x008F5C70)
Data_008F5C70 NFS_COPY_NAME(data_008F5C70) = {0x5f91f83du, 0x3c779b79u};

NFS_COPY_DATA(0x008F5C78)
Data_008F5C78 NFS_COPY_NAME(data_008F5C78) = {
    0x7fcb7abau,
    {
        0xff4fe4b0u, 0xbb61c9e5u, 0xa7bccf63u, 0x5f91f83du, 0x3c779b79u,
        0x7fcb7abau
    }
};

NFS_COPY_DATA(0x008F5C94)
Data_008F5C94 NFS_COPY_NAME(data_008F5C94) = {
    0xff4fe4b0u,
    {
        0xbb61c9e5u, 0xa7bccf63u, 0x5f91f83du, 0x3c779b79u, 0x7fcb7abau,
        0xff4fe4b0u, 0xbb61c9e5u
    }
};

NFS_COPY_DATA(0x008F5CB4)
Data_008F5CB4 NFS_COPY_NAME(data_008F5CB4) = {
    0xa7bccf63u,
    {
        0x5f91f83du, 0x3c779b79u, 0x7fcb7abau, 0xff4fe4b0u, 0xbb61c9e5u,
        0xa7bccf63u, 0x5f91f83du
    }
};

NFS_COPY_DATA(0x008F5CD4)
uint32_t NFS_COPY_NAME(data_008F5CD4) = 0x3c779b79u;

NFS_COPY_DATA(0x008F5D48)
uint32_t NFS_COPY_NAME(data_008F5D48) = 0x00000010u;

NFS_COPY_DATA(0x008F5D4C)
Data_008F5D4C NFS_COPY_NAME(data_008F5D4C) = {
    copsDamagedStatName_ref, rdata_00891120_ref, rdata_0089D5BC_ref,
    rdata_00890FD4_ref, rdata_00892FE8_ref, rdata_00892B98_ref,
    rdata_00892B7C_ref, rdata_0089D608_ref, rdata_0089D5A0_ref
};

NFS_COPY_DATA(0x008F5D70)
uint32_t NFS_COPY_NAME(data_008F5D70) = 0xffffff1au;

NFS_COPY_DATA(0x008F66E0)
uint32_t NFS_COPY_NAME(data_008F66E0) = 0x00000007u;

NFS_COPY_DATA(0x008F66E4)
Data_008F66E4 NFS_COPY_NAME(data_008F66E4) = {
    0x2b936eb7u, 0xaa229cd7u, 0x341f03a0u, 0x600994c4u, 0x681d219cu,
    0x5fde6463u, 0x57d382c9u, 0x00000000u
};

// The lookup tree stores pointers to these handler slots in key order.
using ValueTypeHandlerSlots = NfsPtr[7];
static_assert(sizeof(ValueTypeHandlerSlots) == 0x1c);
NFS_COPY_DATA(0x008F7D28)
static ValueTypeHandlerSlots NFS_COPY_NAME(valueTypeHandlerSlots) = {
    rdata_008A7B40_ref, rdata_008A7984_ref + 0x10,
    rdata_008A7984_ref + 0x20, rdata_008A7984_ref + 0x30,
    rdata_008A7984_ref + 0x40, rdata_008A7984_ref + 0x50,
    rdata_008A7984_ref + 0x60
};
NFS_COPY_ALIAS(data_008F7D28, valueTypeHandlerSlots, 0);

NFS_COPY_DATA(0x008F6704)
Data_008F6704 NFS_COPY_NAME(data_008F6704) = {
    {
        &valueTypeHandlerSlots[1], &valueTypeHandlerSlots[0],
        &valueTypeHandlerSlots[3], &valueTypeHandlerSlots[5],
        &valueTypeHandlerSlots[4], &valueTypeHandlerSlots[6],
        &valueTypeHandlerSlots[2]
    },
    {0x00000000u, 0x00000000u}
};

NFS_COPY_DATA(0x008FAE04)
float NFS_COPY_NAME(data_008FAE04) = 0.00000695f;

NFS_COPY_DATA(0x008FAE08)
float NFS_COPY_NAME(data_008FAE08) = 0.0000118f;

NFS_COPY_DATA(0x008FAE0C)
float NFS_COPY_NAME(data_008FAE0C) = 0.0000244f;

NFS_COPY_DATA(0x008FAE10)
float NFS_COPY_NAME(data_008FAE10) = 0.0f;

NFS_COPY_DATA(0x008FAE14)
float NFS_COPY_NAME(data_008FAE14) = 0.001f;

NFS_COPY_DATA(0x008FAE18)
float NFS_COPY_NAME(data_008FAE18) = 0.001f;

NFS_COPY_DATA(0x008FAE1C)
float NFS_COPY_NAME(data_008FAE1C) = 0.0008f;

NFS_COPY_DATA(0x008FAE20)
Data_008FAE20 NFS_COPY_NAME(data_008FAE20) = {
    0.0f, 0x3f800000u, {0x3f800000u, 0x3f800000u, 0x3f800000u, 0x3f800000u}
};

NFS_COPY_DATA(0x008FAE38)
Data_008FAE38 NFS_COPY_NAME(data_008FAE38) = {
    0x01, {0x00, 0x00, 0x00}, 0x3f800000u
};

NFS_COPY_DATA(0x009018F4)
float NFS_COPY_NAME(data_009018F4) = 0.5f;

NFS_COPY_DATA(0x009018F8)
float NFS_COPY_NAME(data_009018F8) = 0.9f;

NFS_COPY_DATA(0x009018FC)
Data_009018FC NFS_COPY_NAME(data_009018FC) = {0.8f, 0.9f, 0x3f800000u};

NFS_COPY_DATA(0x00901908)
float NFS_COPY_NAME(data_00901908) = 0.3f;

NFS_COPY_DATA(0x0090190C)
Data_0090190C NFS_COPY_NAME(data_0090190C) = {0.6f, 0.9f, 1.0f};

NFS_COPY_DATA(0x00901918)
float NFS_COPY_NAME(data_00901918) = 0.55f;

NFS_COPY_DATA(0x0090191C)
float NFS_COPY_NAME(data_0090191C) = 0.6f;

NFS_COPY_DATA(0x00901920)
float NFS_COPY_NAME(data_00901920) = 0.5f;

NFS_COPY_DATA(0x00901924)
float NFS_COPY_NAME(data_00901924) = 0.8f;

NFS_COPY_DATA(0x00901928)
float NFS_COPY_NAME(data_00901928) = 0.5f;

NFS_COPY_DATA(0x00901934)
Data_00901934 NFS_COPY_NAME(data_00901934) = {0x01, {0x00, 0x00, 0x00}};

NFS_COPY_DATA(0x00901938)
float NFS_COPY_NAME(data_00901938) = 0.0001f;

NFS_COPY_DATA(0x0090193C)
float NFS_COPY_NAME(data_0090193C) = 0.01f;

NFS_COPY_DATA(0x00905CE8)
Data_00905CE8 NFS_COPY_NAME(data_00905CE8) = {
    -1.0f, {0x00800000u, 0x7e800000u}
};

NFS_COPY_DATA(0x0090DCB8)
Data_0090DCB8 NFS_COPY_NAME(data_0090DCB8) = {0x00, {}};

NFS_COPY_DATA(0x0090DCC0)
uint32_t NFS_COPY_NAME(data_0090DCC0) = 0x00000000u;

NFS_COPY_DATA(0x0090DCC4)
uint32_t NFS_COPY_NAME(data_0090DCC4) = 0x00000000u;

NFS_COPY_DATA(0x0090DCC8)
uint32_t NFS_COPY_NAME(data_0090DCC8) = 0x00000000u;

NFS_COPY_DATA(0x0090DCCC)
NfsPtr NFS_COPY_NAME(data_0090DCCC) = nullptr;

NFS_COPY_DATA(0x0090DCD0)
uint32_t NFS_COPY_NAME(data_0090DCD0) = 0x00000000u;

NFS_COPY_DATA(0x0090DCD4)
uint32_t NFS_COPY_NAME(data_0090DCD4) = 0x00000000u;

NFS_COPY_DATA(0x0090DCD8)
uint32_t NFS_COPY_NAME(data_0090DCD8) = 0x00000000u;

NFS_COPY_DATA(0x0090DCDC)
uint32_t NFS_COPY_NAME(data_0090DCDC) = 0x00000000u;

NFS_COPY_DATA(0x0090DCE0)
uint32_t NFS_COPY_NAME(data_0090DCE0) = 0x00000000u;

NFS_COPY_DATA(0x0090DCE4)
uint32_t NFS_COPY_NAME(data_0090DCE4) = 0x00000000u;

NFS_COPY_DATA(0x0090DCE8)
uint32_t NFS_COPY_NAME(data_0090DCE8) = 0x00000000u;

NFS_COPY_DATA(0x0090DCEC)
uint32_t NFS_COPY_NAME(data_0090DCEC) = 0x00000000u;

NFS_COPY_DATA(0x0090DCF0)
uint32_t NFS_COPY_NAME(data_0090DCF0) = 0x00000000u;

NFS_COPY_DATA(0x0090DCF4)
uint32_t NFS_COPY_NAME(data_0090DCF4) = 0x00000000u;

NFS_COPY_DATA(0x0090DCF8)
Data_0090DCF8 NFS_COPY_NAME(data_0090DCF8) = {0x00000000u, {}};

NFS_COPY_DATA(0x008F42C4)
uint32_t NFS_COPY_NAME(data_008F42C4) = 0xffffffffu;

NFS_COPY_DATA(0x0090D8C8)
uint32_t NFS_COPY_NAME(data_0090D8C8) = 0x00000000u;

}  // namespace nfs::copy

namespace nfs::copy {

NFS_COPY_REF(rdata_008A0D18);
NFS_COPY_REF(rdata_008A0D40);
NFS_COPY_REF(rdata_008A0D38);
NFS_COPY_REF(rdata_008A0D08);
NFS_COPY_REF(rdata_008A0D30);
NFS_COPY_REF(rdata_008A0D24);
NFS_COPY_REF(rdata_008A0D20);

}  // namespace nfs::copy

namespace nfs::attrib {

NFS_COPY_DATA(0x008F876C)
JunkmanSlotStorage junkmanSlotStorage = {
    0.05f,
    {
        0x3e19999au, 0x3dcccccdu, 0x3dcccccdu, 0x457a0000u, 0x3e99999au,
        0x3f800000u, 0x00000078u, 0x3fa00000u, 0x3d4ccccdu, 0x000000a0u,
        0x3e4ccccdu, 0x3dcccccdu
    },
    {
        {0u, copy::rdata_008A0D18_ref, 0xbd38d1cau, 0x75b0f76bu,
         0x34e73f83u, 0xc5860f58u, 0xbd38d1cau},
        {1u, copy::rdata_008A0D40_ref, 0x36350867u, 0x4e168120u,
         0x552c3d22u, 0x56c63b6fu, 0x36350867u},
        {2u, copy::rdata_008A0D38_ref, 0xafa210f0u, 0xf62a062du,
         0x7845f9bcu, 0xb6495c9eu, 0xafa210f0u},
        {3u, copy::rdata_008A0D08_ref, 0x07a7a3e5u, 0x860e4531u,
         0x170d5554u, 0x25ae629au, 0x07a7a3e5u},
        {4u, copy::rdata_008A0D30_ref, 0xf1f5fbc7u, 0x7708db25u,
         0xb12ccb69u, 0x9206efd2u, 0xf1f5fbc7u},
        {5u, copy::rdata_008A0D24_ref, 0xc92a0142u, 0x7202e66eu,
         0x7f440672u, 0x7546359eu, 0xc92a0142u},
        {6u, copy::rdata_008A0D20_ref, 0xb1669f64u, 0x9dc66e81u,
         0x8f37beaeu, 0x452d2634u, 0xb1669f64u},
        {7u, nullptr, 0u, 0u, 0u, 0u, 0u},
    },
    {0x00800000u, 0x7e800000u, 0x3c000000u, 0x00000000u},
};

NFS_COPY_ALIAS(data_008F876C, junkman_slot_storage, 0x0);
NFS_COPY_ALIAS(data_008F87A8, junkman_slot_storage, 0x3c);

}  // namespace nfs::attrib

namespace nfs::attrib {

NFS_COPY_DATA(0x0090D8E8)
constinit MakerEntry* NFS_COPY_NAME(behaviourMakerRegistryHead) = nullptr;
NFS_COPY_ALIAS(data_0090D8E8, behaviourMakerRegistryHead, 0);

NFS_COPY_DATA(0x0090DCBC)
constinit Database* NFS_COPY_NAME(currentDatabase) = nullptr;
NFS_COPY_ALIAS(data_0090DCBC, currentDatabase, 0);

}  // namespace nfs::attrib
