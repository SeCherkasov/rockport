// .data: frontend.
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
#include "game/frontend/loading/package_names.h"
#include "game/frontend/resources/hud_customization_index.h"
#include "core/original_data/unreferenced/objects.h"
#include "game/frontend/original_data/objects.h"
#include "game/frontend/save/storage_feature_gates.h"
#include "core/original_data/shared/objects.h"

namespace nfs::copy {

NFS_COPY_REF(rdata_0089A7A0);
NFS_COPY_REF(rdata_0089A7B8);
NFS_COPY_REF(rdata_0089A7D0);
NFS_COPY_REF(rdata_0089A7E8);
NFS_COPY_REF(rdata_0089A800);
NFS_COPY_REF(rdata_0089A818);
NFS_COPY_REF(rdata_0089A834);
NFS_COPY_REF(rdata_0089A84C);
NFS_COPY_REF(rdata_0089A864);
NFS_COPY_REF(rdata_0089A87C);
NFS_COPY_REF(rdata_0089A894);
NFS_COPY_REF(rdata_0089A8B4);
NFS_COPY_REF(rdata_0089A8CC);
NFS_COPY_REF(rdata_0089A8E4);
NFS_COPY_REF(rdata_0089A8F8);
NFS_COPY_REF(rdata_0089A90C);
NFS_COPY_REF(rdata_0089A920);
NFS_COPY_REF(rdata_0089A934);
NFS_COPY_REF(rdata_0089A948);
NFS_COPY_REF(rdata_0089A95C);
NFS_COPY_REF(rdata_0089A970);
NFS_COPY_REF(rdata_0089A984);
NFS_COPY_REF(rdata_0089A998);
NFS_COPY_REF(rdata_0089A9AC);
NFS_COPY_REF(rdata_0089A9C0);
NFS_COPY_REF(rdata_0089A9D4);
NFS_COPY_REF(rdata_0089A9E8);
NFS_COPY_REF(rdata_0089A9FC);
NFS_COPY_REF(rdata_0089AA10);
NFS_COPY_REF(rdata_0089AA1C);
NFS_COPY_REF(rdata_0089AA38);
NFS_COPY_REF(rdata_0089AA50);
NFS_COPY_REF(rdata_0089AA68);
NFS_COPY_REF(rdata_0089AA84);
NFS_COPY_REF(rdata_0089AA9C);
NFS_COPY_REF(rdata_0089AAB0);
NFS_COPY_REF(rdata_0089AAC0);
NFS_COPY_REF(rdata_0089AAD8);
NFS_COPY_REF(rdata_0089AE20);

NFS_COPY_CODE(5981376);
NFS_COPY_REF(bss_0091C300);
NFS_COPY_REF(bss_0091C9C0);
NFS_COPY_REF(bss_0091CA00);
NFS_COPY_REF(bss_009B9E8D);
NFS_COPY_REF(rdata_00890978);
NFS_COPY_REF(rdata_00897304);
NFS_COPY_REF(rdata_0089733C);
NFS_COPY_REF(rdata_0089A65C);
NFS_COPY_REF(rdata_0089A678);
NFS_COPY_REF(rdata_0089A690);
NFS_COPY_REF(rdata_0089A6A4);
NFS_COPY_REF(rdata_0089A6C0);
NFS_COPY_REF(rdata_0089A6D8);
NFS_COPY_REF(rdata_0089A6F0);
NFS_COPY_REF(rdata_0089A708);
NFS_COPY_REF(rdata_0089A71C);
NFS_COPY_REF(rdata_0089A730);
NFS_COPY_REF(rdata_0089A744);
NFS_COPY_REF(rdata_0089A75C);
NFS_COPY_REF(rdata_0089A770);
NFS_COPY_REF(rdata_0089A784);
NFS_COPY_REF(rdata_0089A794);
NFS_COPY_REF(rdata_0089AC88);
NFS_COPY_REF(rdata_0089AC9C);
NFS_COPY_REF(rdata_0089ACB0);
NFS_COPY_REF(rdata_0089ACC0);
NFS_COPY_REF(rdata_0089ACD0);
NFS_COPY_REF(rdata_0089ACE0);
NFS_COPY_REF(rdata_0089ACF0);
NFS_COPY_REF(rdata_0089AD00);
NFS_COPY_REF(rdata_0089AD10);
NFS_COPY_REF(rdata_0089AD1C);
NFS_COPY_REF(rdata_0089AD28);
NFS_COPY_REF(rdata_0089AD38);
NFS_COPY_REF(rdata_0089AD44);
NFS_COPY_REF(rdata_0089AD50);
NFS_COPY_REF(rdata_0089AD5C);
NFS_COPY_REF(rdata_0089AD68);
NFS_COPY_REF(rdata_0089AD78);
NFS_COPY_REF(rdata_0089AD88);
NFS_COPY_REF(rdata_0089AD98);
NFS_COPY_REF(rdata_0089ADA8);
NFS_COPY_REF(rdata_0089ADB8);
NFS_COPY_REF(rdata_0089ADC8);
NFS_COPY_REF(rdata_0089ADD8);
NFS_COPY_REF(rdata_0089ADE8);
NFS_COPY_REF(rdata_0089ADF4);
NFS_COPY_REF(rdata_0089AE00);
NFS_COPY_REF(rdata_0089AE0C);
NFS_COPY_REF(rdata_0089AE38);
NFS_COPY_REF(rdata_0089AE54);
NFS_COPY_REF(rdata_0089AE64);
NFS_COPY_REF(rdata_0089AE78);
NFS_COPY_REF(rdata_0089AE8C);
NFS_COPY_REF(rdata_0089AEA4);
NFS_COPY_REF(rdata_0089AEC4);
NFS_COPY_REF(rdata_0089AEDC);
NFS_COPY_REF(rdata_0089AEF4);
NFS_COPY_REF(rdata_0089AF0C);
NFS_COPY_REF(rdata_0089AF20);
NFS_COPY_REF(rdata_0089AF30);
NFS_COPY_REF(rdata_0089AF44);
NFS_COPY_REF(rdata_0089AF58);
NFS_COPY_REF(rdata_0089AF6C);
NFS_COPY_REF(rdata_0089AF84);
NFS_COPY_REF(rdata_0089AFA4);
NFS_COPY_REF(rdata_0089AFC8);
NFS_COPY_REF(rdata_0089AFE4);
NFS_COPY_REF(rdata_0089AFFC);
NFS_COPY_REF(rdata_0089B018);
NFS_COPY_REF(rdata_0089B028);
NFS_COPY_REF(rdata_0089B044);
NFS_COPY_REF(rdata_0089B628);
NFS_COPY_REF(rdata_0089CD78);
NFS_COPY_REF(rdata_0089F8D0);
NFS_COPY_REF(rdata_0089F904);
NFS_COPY_REF(rdata_0089F928);
NFS_COPY_REF(rdata_0089F948);
NFS_COPY_REF(rdata_0089F974);
NFS_COPY_REF(rdata_0089F99C);
NFS_COPY_REF(rdata_0089F9C8);
NFS_COPY_REF(rdata_0089F9F4);
NFS_COPY_REF(rdata_0089FA38);
NFS_COPY_REF(rdata_0089FA70);
NFS_COPY_REF(rdata_0089FAA8);
NFS_COPY_REF(rdata_0089FAC0);
NFS_COPY_REF(rdata_0089FC64);
NFS_COPY_REF(rdata_0089FC6C);
NFS_COPY_REF(rdata_0089FC78);
NFS_COPY_REF(rdata_0089FC80);
NFS_COPY_REF(rdata_0089FC88);
NFS_COPY_REF(rdata_0089FC90);
NFS_COPY_REF(rdata_0089FC98);
NFS_COPY_REF(rdata_0089FCA0);
NFS_COPY_REF(rdata_0089FCA8);
NFS_COPY_REF(rdata_0089FCB0);
NFS_COPY_REF(rdata_0089FCBC);
NFS_COPY_REF(rdata_0089FCC4);
NFS_COPY_REF(rdata_0089FCCC);
NFS_COPY_REF(rdata_0089FCD4);
NFS_COPY_REF(rdata_0089FCE0);
NFS_COPY_REF(rdata_0089FCE8);
NFS_COPY_REF(rdata_0089FCF0);
NFS_COPY_REF(rdata_0089FCF8);
NFS_COPY_REF(rdata_0089FD00);
NFS_COPY_REF(rdata_0089FD08);
NFS_COPY_REF(rdata_0089FD10);
NFS_COPY_REF(rdata_0089FD18);
NFS_COPY_REF(rdata_0089FD20);
NFS_COPY_REF(rdata_0089FD2C);
NFS_COPY_REF(rdata_0089FD34);
NFS_COPY_REF(rdata_0089FD3C);
NFS_COPY_REF(rdata_0089FD44);
NFS_COPY_REF(rdata_0089FD4C);
NFS_COPY_REF(rdata_0089FD54);
NFS_COPY_REF(rdata_0089FD5C);
NFS_COPY_REF(rdata_0089FD64);
NFS_COPY_REF(rdata_0089FD6C);
NFS_COPY_REF(rdata_0089FD74);
NFS_COPY_REF(rdata_0089FD7C);
NFS_COPY_REF(rdata_0089FD84);
NFS_COPY_REF(rdata_0089FD8C);
NFS_COPY_REF(rdata_0089FD94);
NFS_COPY_REF(rdata_0089FD9C);
NFS_COPY_REF(rdata_0089FDA4);
NFS_COPY_REF(rdata_0089FDAC);
NFS_COPY_REF(rdata_0089FDB4);
NFS_COPY_REF(rdata_0089FDC0);
NFS_COPY_REF(rdata_0089FDC8);
NFS_COPY_REF(rdata_0089FDD0);
NFS_COPY_REF(rdata_0089FF20);
NFS_COPY_REF(rdata_0089FF40);
NFS_COPY_REF(rdata_0089FF50);
NFS_COPY_REF(rdata_0089FF60);
NFS_COPY_REF(rdata_0089FF78);
NFS_COPY_REF(rdata_0089FF84);
NFS_COPY_REF(rdata_0089FF94);
NFS_COPY_REF(rdata_0089FFA8);
NFS_COPY_REF(rdata_0089FFC0);
NFS_COPY_REF(rdata_0089FFCC);
NFS_COPY_REF(rdata_0089FFE0);
NFS_COPY_REF(rdata_0089FFF8);
NFS_COPY_REF(rdata_008A000C);
NFS_COPY_REF(rdata_008A0024);
NFS_COPY_REF(rdata_008A0034);
NFS_COPY_REF(rdata_008A0040);
NFS_COPY_REF(rdata_008A004C);
NFS_COPY_REF(rdata_008A005C);
NFS_COPY_REF(rdata_008A0070);
NFS_COPY_REF(rdata_008A007C);
NFS_COPY_REF(rdata_008A0084);
NFS_COPY_REF(rdata_008A0090);
NFS_COPY_REF(rdata_008A00A8);
NFS_COPY_REF(rdata_008A00B8);
NFS_COPY_REF(rdata_008A00CC);
NFS_COPY_REF(rdata_008A00DC);
NFS_COPY_REF(rdata_008A00EC);
NFS_COPY_REF(rdata_008A00F8);
NFS_COPY_REF(rdata_008A0128);
NFS_COPY_REF(rdata_008A0158);
NFS_COPY_REF(rdata_008A04A4);
NFS_COPY_REF(rdata_008A2B48);
NFS_COPY_REF(rdata_008A2B58);
NFS_COPY_REF(rdata_008A2B64);
NFS_COPY_REF(rdata_008A2B74);
NFS_COPY_REF(rdata_008A2B80);
NFS_COPY_REF(rdata_008A866C);
NFS_COPY_REF(rdata_008A92A8);
NFS_COPY_REF(rdata_008B724C);
NFS_COPY_REF(rdata_008B7258);
NFS_COPY_REF(rdata_008B7260);
NFS_COPY_REF(rdata_008B726C);
NFS_COPY_REF(rdata_008B7274);
NFS_COPY_REF(rdata_008B727C);
NFS_COPY_REF(rdata_008B7284);
NFS_COPY_REF(rdata_008B728C);
NFS_COPY_REF(rdata_008B7294);
NFS_COPY_REF(rdata_008B729C);
NFS_COPY_REF(rdata_008B72A4);
NFS_COPY_REF(rdata_008B72AC);

NFS_COPY_DATA(0x008F3220)
NfsPtr NFS_COPY_NAME(data_008F3220) = rdata_0089B044_ref;

NFS_COPY_DATA(0x008F3224)
NfsPtr NFS_COPY_NAME(data_008F3224) = rdata_0089B028_ref;

NFS_COPY_DATA(0x008F3228)
NfsPtr NFS_COPY_NAME(data_008F3228) = rdata_0089B018_ref;

NFS_COPY_DATA(0x008F3254)
Data_008F3254 NFS_COPY_NAME(data_008F3254) = {
    rdata_0089AF44_ref, rdata_0089AF30_ref
};

NFS_COPY_DATA(0x008F325C)
NfsPtr NFS_COPY_NAME(data_008F325C) = rdata_0089AF20_ref;

NFS_COPY_DATA(0x008F3260)
NfsPtr NFS_COPY_NAME(data_008F3260) = rdata_0089AF0C_ref;

NFS_COPY_DATA(0x008F3264)
NfsPtr NFS_COPY_NAME(data_008F3264) = rdata_0089AEF4_ref;

NFS_COPY_DATA(0x008F3268)
NfsPtr NFS_COPY_NAME(data_008F3268) = rdata_0089AEDC_ref;

NFS_COPY_DATA(0x008F326C)
Data_008F326C NFS_COPY_NAME(data_008F326C) = {
    rdata_0089AEC4_ref, rdata_0089AEA4_ref
};

NFS_COPY_DATA(0x008F3274)
NfsPtr NFS_COPY_NAME(data_008F3274) = rdata_0089AE8C_ref;

NFS_COPY_DATA(0x008F3278)
NfsPtr NFS_COPY_NAME(data_008F3278) = rdata_0089AE78_ref;

NFS_COPY_DATA(0x008F327C)
NfsPtr NFS_COPY_NAME(data_008F327C) = rdata_0089AE64_ref;

NFS_COPY_DATA(0x008F3280)
NfsPtr NFS_COPY_NAME(data_008F3280) = rdata_0089B044_ref;

NFS_COPY_DATA(0x008F3284)
NfsPtr NFS_COPY_NAME(data_008F3284) = rdata_0089AE54_ref;

NFS_COPY_DATA(0x008F3288)
Data_008F3288 NFS_COPY_NAME(data_008F3288) = {
    rdata_0089AE38_ref,
    {
        0x61726c50u, 0x61726c51u, 0x61726c52u, 0x61726c53u, 0x61726c54u,
        0x61726c55u, 0x61726c56u, 0x61726c57u, 0x61726c58u
    }
};

NFS_COPY_DATA(0x008F32B4)
Data_008F32B4 NFS_COPY_NAME(data_008F32B4) = {
    rdata_0089AE0C_ref, rdata_0089AE00_ref
};

NFS_COPY_DATA(0x008F32BC)
Data_008F32BC NFS_COPY_NAME(data_008F32BC) = {
    0xffffffffu,
    {
        {0x00000019u, {rdata_0089ADF4_ref, rdata_0089ADE8_ref}},
        {0x0000004bu, {rdata_0089ADD8_ref, rdata_0089ADC8_ref}},
        {0x00000096u, {rdata_0089ADB8_ref, rdata_0089ADA8_ref}},
        {0x0000012cu, {rdata_0089AD98_ref, rdata_0089AD88_ref}},
        {0x00000000u, {rdata_0089AD78_ref, rdata_0089AD68_ref}}
    }
};

NFS_COPY_DATA(0x008F32FC)
uint32_t NFS_COPY_NAME(data_008F32FC) = 0x00000001u;

NFS_COPY_DATA(0x008F3300)
Data_008F3300 NFS_COPY_NAME(data_008F3300) = {
    {0x61726c50u, 0x61726c51u, 0x61726c52u, 0x61726c53u},
    {'o', 't', 'h', 'e', 'r', 'p', 'l', 'a', 'y', 'e', 'r', 0, 0, 0, 0, 0}
};

NFS_COPY_DATA(0x008F3320)
Data_008F3320 NFS_COPY_NAME(data_008F3320) = {
    0x00000000u, 0xc33d7ae7u, 0xdc764d91u, 0xa403c822u, 0xc4c7edbeu,
    0xbac0f186u, 0x10811591u, 0xd152ed92u, 0x00000000u, 0xc91d620fu,
    0xa5b53f2bu, 0x0a276384u, 0xa0c5d893u, 0xdbff7776u, 0x1c775494u,
    0x017b2522u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
    0x00000000u, 0x00000000u
};

NFS_COPY_DATA(0x008F3378)
Data_008F3378 NFS_COPY_NAME(data_008F3378) = {
    0x64929379u, 0x64929379u, 0x64929379u
};

NFS_COPY_DATA(0x008F3384)
Data_008F3384 NFS_COPY_NAME(data_008F3384) = {
    0x29b37f6du, 0x29b37f6du, 0x29b37f6du
};

NFS_COPY_DATA(0x008F3390)
Data_008F3390 NFS_COPY_NAME(data_008F3390) = {
    0x60234f76u, 0x60234f76u, 0x60234f76u
};

NFS_COPY_DATA(0x008F339C)
Data_008F339C NFS_COPY_NAME(data_008F339C) = {
    0x649103eau, 0x649103eau, 0x649103eau, 0x648828ebu, 0x648828ebu,
    0x648828ebu, 0x29b37dbdu, 0x29b37dbdu, 0x29b37dbdu, 0x649293a7u,
    0x649293a7u, 0x649293a7u, 0x648ca5a7u, 0x648ca5a7u, 0x648ca5a7u
};

NFS_COPY_DATA(0x008F33D8)
Data_008F33D8 NFS_COPY_NAME(data_008F33D8) = {
    0xa89d8f41u, 0xf760eabeu, 0xcfceea1du, 0x7a451075u, 0x739694a6u,
    0x81b5fbaau, 0xb0e04759u, 0x178df2f2u, 0x649293a7u, 0x648ca5a7u,
    0xa89d8f41u, 0xf760eabeu, 0xcfceea1du, 0x1898b7c1u, 0x739694a6u,
    0x81b5fbaau, 0xb0e04759u, 0x178df2f2u, 0x649293a7u, 0x648ca5a7u
};

NFS_COPY_DATA(0x008F3738)
Data_008F3738 NFS_COPY_NAME(data_008F3738) = {0xffu, 0xffu, 0xffu, 0xffu, 1u};

NFS_COPY_DATA(0x008F374C)
uint32_t NFS_COPY_NAME(data_008F374C) = 0x00000001u;

NFS_COPY_DATA(0x008F3750)
Data_008F3750 NFS_COPY_NAME(data_008F3750) = {"unknown"};

NFS_COPY_DATA(0x008F3790)
Data_008F3790 NFS_COPY_NAME(data_008F3790) = {"unknown"};

NFS_COPY_DATA(0x008F37D0)
Data_008F37D0 NFS_COPY_NAME(data_008F37D0) = {"unknown"};

NFS_COPY_DATA(0x008F3810)
NfsPtr NFS_COPY_NAME(data_008F3810) = rdata_00897304_ref;

NFS_COPY_DATA(0x008F3948)
Data_008F3948 NFS_COPY_NAME(data_008F3948) = {
    {
        bss_0091C300_ref, bss_0091C9C0_ref, bss_0091CA00_ref,
        rdata_0089A794_ref, rdata_0089A784_ref, rdata_0089A770_ref,
        rdata_0089A75C_ref, rdata_0089A744_ref, rdata_0089A730_ref,
        rdata_0089A71C_ref, rdata_0089A708_ref, rdata_0089A6F0_ref,
        rdata_0089A6D8_ref, rdata_0089A6C0_ref, rdata_0089A6A4_ref,
        rdata_0089A690_ref, rdata_0089A678_ref, rdata_0089A65C_ref
    },
    {0x00800000u, 0x7e800000u, 0x3c000000u}
};

NFS_COPY_DATA(0x008F399C)
Data_008F399C NFS_COPY_NAME(data_008F399C) = {
    rdata_0089CD78_ref, 0x01010000u, {},
    {
        0x3f800000u, 0x3f800000u, 0xc0966666u, 0x00000000u, 0x3fcccccdu,
        0xc0966666u, 0x00000000u, 0x3fcccccdu
    },
    {}, {0x41c00000u, 0x41c00000u, 0x3f000000u, 0x3f000000u}, {},
    {0x00002525u, 0x00006464u}
};

NFS_COPY_DATA(0x008F3A24)
Data_008F3A24 NFS_COPY_NAME(data_008F3A24) = {
    0x841c21afu, 0xe85326e2u, 0x00000000u, 0x7b678309u, 0xeb3dbad4u,
    0x27d0bb77u, 0xb5f2efdbu, 0xb5f2efdcu, 0xb5f2efddu, 0x02ed2c9cu,
    0x02ed2c9du, 0x02ed2c9eu, 0x4fe7695du, 0x4fe7695eu, 0x4fe7695fu,
    0x9ce1a61eu, 0x9ce1a61fu, 0x9ce1a620u, 0xe9dbe2dfu, 0xe9dbe2e0u,
    0xe9dbe2e1u, 0x36d61fa0u, 0x36d61fa1u, 0x36d61fa2u, 0x83d05c61u,
    0x83d05c62u, 0x83d05c63u, 0xd0ca9922u, 0xd0ca9923u, 0xd0ca9924u,
    0x1dc4d5e3u, 0x1dc4d5e4u, 0x1dc4d5e5u
};

NFS_COPY_DATA(0x008F3AA8)
float NFS_COPY_NAME(data_008F3AA8) = 0.1f;

NFS_COPY_DATA(0x008F3AAC)
Data_008F3AAC NFS_COPY_NAME(data_008F3AAC) = {0x01, {0x00, 0x00, 0x00}};

NFS_COPY_DATA(0x008F3AB0)
Data_008F3AB0 NFS_COPY_NAME(data_008F3AB0) = {100.0f, {}};

NFS_COPY_DATA(0x008F3C1C)
Data_008F3C1C NFS_COPY_NAME(data_008F3C1C) = {
    0x00000000u, 0xe815bc6du, 0xc9a64efbu, 0x443fab5au, 0xac122037u,
    0x4342d430u, 0x442e5f4fu, 0xffc2867cu, 0xeac720d3u
};

NFS_COPY_DATA(0x008F3C40)
float NFS_COPY_NAME(data_008F3C40) = 0.5f;

NFS_COPY_DATA(0x008F3C48)
NfsPtr NFS_COPY_NAME(data_008F3C48) = rdata_008A0158_ref;

NFS_COPY_DATA(0x008F3C4C)
NfsPtr NFS_COPY_NAME(data_008F3C4C) = rdata_008A0158_ref;

NFS_COPY_DATA(0x008F3C50)
NfsPtr NFS_COPY_NAME(data_008F3C50) = rdata_008A0158_ref;

NFS_COPY_DATA(0x008F4000)
NfsPtr NFS_COPY_NAME(data_008F4000) = rdata_0089733C_ref;

NFS_COPY_DATA(0x008F4004)
uint32_t NFS_COPY_NAME(data_008F4004) = 0xffffffffu;

NFS_COPY_DATA(0x008F41C0)
uint32_t NFS_COPY_NAME(data_008F41C0) = 0xffffffffu;

NFS_COPY_DATA(0x008F41C4)
Data_008F41C4 NFS_COPY_NAME(data_008F41C4) = {0x0000000au, rdata_0089FDD0_ref};

NFS_COPY_DATA(0x008F41CC)
Data_008F41CC NFS_COPY_NAME(data_008F41CC) = {
    0x7447c0e3u, 0xbc4ce12fu, 0x63eb6a03u, 0xbd498562u, 0x46573b3fu,
    0xbc4cae38u, 0xbd383957u, 0xe2ab0284u, 0x438da7c0u, 0xbcdd9448u, 0x00000000u
};

NFS_COPY_DATA(0x008F41F8)
Data_008F41F8 NFS_COPY_NAME(data_008F41F8) = {
    {
        rdata_0089FDC8_ref, rdata_0089FDC0_ref, rdata_0089FDB4_ref + 0x8,
        rdata_0089FDB4_ref, rdata_0089FDAC_ref, rdata_0089FDA4_ref,
        rdata_0089FD9C_ref, rdata_0089FD94_ref, rdata_0089FD8C_ref,
        rdata_0089FD84_ref, rdata_0089FD7C_ref, rdata_0089FD74_ref,
        rdata_0089FD6C_ref, rdata_0089FD64_ref, rdata_0089FD5C_ref,
        rdata_0089FD54_ref, rdata_0089FD4C_ref, rdata_0089FD44_ref,
        rdata_0089FD3C_ref, rdata_0089FD34_ref, rdata_0089FD2C_ref,
        rdata_0089FD20_ref + 0x8, rdata_0089FD20_ref, rdata_0089FD18_ref,
        rdata_0089FD10_ref, rdata_0089FD08_ref, rdata_0089FD00_ref,
        rdata_0089FCF8_ref, rdata_0089FCF0_ref, rdata_0089FCE8_ref,
        rdata_0089FCE0_ref, rdata_0089FCD4_ref + 0x8, rdata_0089FCD4_ref,
        rdata_0089FCCC_ref, rdata_0089FCC4_ref, rdata_0089FCBC_ref,
        rdata_0089FCB0_ref + 0x8, rdata_0089FCB0_ref, rdata_0089FCA8_ref,
        rdata_0089FCA0_ref, rdata_0089FC98_ref, rdata_0089FC90_ref,
        rdata_0089FC88_ref, rdata_0089FC80_ref, rdata_0089FC78_ref,
        rdata_0089FC6C_ref + 0x8, rdata_0089FC6C_ref, rdata_0089FC64_ref
    },
    0x00000018u
};

NFS_COPY_DATA(0x008F42BC)
uint32_t NFS_COPY_NAME(data_008F42BC) = 0x00000001u;

NFS_COPY_DATA(0x008F42C0)
float NFS_COPY_NAME(data_008F42C0) = 0.75f;

NFS_COPY_DATA(0x008F42C8)
Data_008F42C8 NFS_COPY_NAME(data_008F42C8) = {"*pcnfs06.ea.com"};

NFS_COPY_DATA(0x008F42E8)
Data_008F42E8 NFS_COPY_NAME(data_008F42E8) = {0x78c8, {0x00, 0x00}};

NFS_COPY_DATA(0x008F42EC)
Data_008F42EC NFS_COPY_NAME(data_008F42EC) = {"127.0.0.1"};

NFS_COPY_DATA(0x008F430C)
Data_008F430C NFS_COPY_NAME(data_008F430C) = {0x26ac, {0x00, 0x00}};

NFS_COPY_DATA(0x008F4310)
float NFS_COPY_NAME(data_008F4310) = 0.25f;

NFS_COPY_DATA(0x008F4314)
uint32_t NFS_COPY_NAME(data_008F4314) = 0x00000005u;

NFS_COPY_DATA(0x008F4318)
Data_008F4318 NFS_COPY_NAME(data_008F4318) = {rdata_00890978_ref, {}};

NFS_COPY_DATA(0x008F48E8)
Group_008F48E8 NFS_COPY_NAME(group_008F48E8) = {
    {
        0xffffffffu,
        {
            0x00000000u, 0x5e5c5f2eu, 0x5e5c5f2eu, 0xb70ff4a4u, 0x5e5c5f2eu,
            0x56afe190u, 0x63aa639du, 0x63aa639du, 0x63aa639du, 0x63aa639du,
            0x63aa639du, 0xb70ff4a4u, 0xb70ff4a4u, 0x5e5c5f2eu, 0x13121940u,
            0xdc1cd97du, 0x13121940u, 0x13121940u, 0x13121940u, 0xb70ff4a4u,
            0x13121940u, 0x018ae810u, 0xd38df194u, 0xd38df194u, 0xd38df194u,
            0xd38df194u, 0x619b23b0u, 0x018ae810u, 0x018ae810u, 0x018ae810u,
            0xb70ff4a4u, 0x6ab80afau, 0xf8b4303bu, 0xf8b4303bu, 0xf8b4303bu,
            0xf8b4303bu, 0xab1032fau, 0xab1032fau, 0xab1032fau, 0xab1032fau,
            0xab1032fau, 0xff0e7232u, 0xff0e7232u, 0xff0e7232u, 0xff0e7232u,
            0xff0e7232u, 0xb864880du, 0xb864880du, 0xb864880du, 0xb864880du,
            0xb864880du, 0xdc03c093u, 0xdc03c093u, 0xdc03c093u, 0xdc03c093u,
            0xdc03c093u, 0xdc1cd97du, 0xdc1cd97du, 0xdc1cd97du, 0xdc1cd97du,
            0x018ae810u, 0x56afe190u, 0x56afe190u, 0x56afe190u, 0x56afe190u,
            0x5e5c5f2eu, 0x1cedc132u, 0x1cedc132u, 0x1cedc132u, 0x1cedc132u,
            0x1cedc132u, 0x619b23b0u, 0x619b23b0u, 0x619b23b0u, 0x619b23b0u,
            0x619b23b0u, 0x6ab80afau, 0x6ab80afau, 0x6ab80afau, 0x6ab80afau,
            0x6ab80afau, 0x6369f4b8u, 0x6369f4b8u, 0x6369f4b8u, 0x6369f4b8u,
            0x6369f4b8u, 0x00000000u, 0x63aa639du, 0x63aa639du, 0x63aa639du,
            0x63aa639du, 0x63aa639du
        },
        {},
        {
            0x13121940u, 0x13121940u, 0x13121940u, 0x13121940u, 0x13121940u,
            0xf9d402e4u, 0xf9d402e4u, 0xf9d402e4u, 0xf9d402e4u, 0xf9d402e4u,
            0xd38df194u, 0xd38df194u, 0xd38df194u, 0xd38df194u, 0xd38df194u,
            0x018ae810u, 0x018ae810u, 0x018ae810u, 0x018ae810u, 0x018ae810u,
            0x6ab80afau, 0x6ab80afau, 0x6ab80afau, 0x6ab80afau, 0x6ab80afau,
            0xab1032fau, 0xab1032fau, 0xab1032fau, 0xab1032fau, 0xab1032fau,
            0xff0e7232u, 0xff0e7232u, 0xff0e7232u, 0xff0e7232u, 0xff0e7232u,
            0xb864880du, 0xb864880du, 0xb864880du, 0xb864880du, 0xb864880du,
            0xdc03c093u, 0xdc03c093u, 0xdc03c093u, 0xdc03c093u, 0xdc03c093u,
            0xb70ff4a4u, 0xb70ff4a4u, 0xb70ff4a4u, 0xb70ff4a4u, 0xb70ff4a4u,
            0x5e5c5f2eu, 0x5e5c5f2eu, 0x5e5c5f2eu, 0x5e5c5f2eu, 0x5e5c5f2eu,
            0x1cedc132u, 0x1cedc132u, 0x1cedc132u, 0x1cedc132u, 0x1cedc132u
        },
        {},
        {
            0x6ab80afau, 0x6ab80afau, 0x6ab80afau, 0x6ab80afau, 0xb70ff4a4u,
            0x63aa639du, 0x63aa639du, 0x63aa639du, 0x63aa639du, 0x63aa639du,
            0x619b23b0u, 0x619b23b0u, 0x619b23b0u, 0x619b23b0u, 0x5e5c5f2eu,
            0x13121940u, 0x13121940u, 0xb70ff4a4u, 0xdc1cd97du, 0xdc1cd97du,
            0x5e5c5f2eu, 0x5e5c5f2eu, 0x5e5c5f2eu, 0xb70ff4a4u, 0xd38df194u,
            0xb70ff4a4u, 0x018ae810u, 0x018ae810u, 0x5e5c5f2eu, 0x13121940u,
            0x018ae810u, 0xb70ff4a4u, 0x13121940u, 0x56afe190u, 0x56afe190u,
            0xab1032fau, 0xab1032fau, 0xab1032fau, 0xab1032fau, 0xab1032fau,
            0xff0e7232u, 0xff0e7232u, 0xff0e7232u, 0xff0e7232u, 0xff0e7232u,
            0xb864880du, 0xb864880du, 0xb864880du, 0xb864880du, 0xb864880du,
            0xdc03c093u, 0xdc03c093u, 0xdc03c093u, 0xdc03c093u, 0xdc03c093u,
            0xd38df194u, 0xd38df194u, 0xd38df194u, 0x018ae810u, 0xf8b4303bu,
            0xf8b4303bu, 0xf8b4303bu, 0xf8b4303bu, 0x13121940u, 0x018ae810u,
            0x1cedc132u, 0x1cedc132u, 0x1cedc132u, 0x1cedc132u, 0x1cedc132u,
            0xdc1cd97du, 0xdc1cd97du, 0xdc1cd97du, 0xd38df194u, 0x619b23b0u,
            0x56afe190u, 0x56afe190u, 0x56afe190u, 0xf8b4303bu, 0x6ab80afau,
            0x6369f4b8u, 0x6369f4b8u, 0x6369f4b8u, 0x6369f4b8u, 0x6369f4b8u,
            0x00000000u, 0x6ab80afau, 0x018ae810u, 0x6ab80afau, 0x6ab80afau,
            0xb70ff4a4u, 0x63aa639du, 0x63aa639du, 0x63aa639du, 0x63aa639du,
            0x63aa639du, 0x619b23b0u, 0x5e5c5f2eu, 0x619b23b0u, 0x619b23b0u,
            0x5e5c5f2eu, 0x13121940u, 0x13121940u, 0xd38df194u, 0xdc1cd97du,
            0xd38df194u, 0x5e5c5f2eu, 0xb70ff4a4u, 0xb70ff4a4u, 0xb70ff4a4u,
            0xf8b4303bu, 0xb70ff4a4u, 0x619b23b0u, 0xf8b4303bu, 0x5e5c5f2eu,
            0x13121940u, 0x018ae810u, 0x6ab80afau, 0x13121940u, 0x56afe190u,
            0xf8b4303bu, 0xab1032fau, 0xab1032fau, 0xab1032fau, 0xab1032fau,
            0xab1032fau, 0xff0e7232u, 0xff0e7232u, 0xff0e7232u, 0xff0e7232u,
            0xff0e7232u, 0xb864880du, 0xb864880du, 0xb864880du, 0xb864880du,
            0xb864880du, 0xdc03c093u, 0xdc03c093u, 0xdc03c093u, 0xdc03c093u,
            0xdc03c093u, 0x13121940u, 0x56afe190u, 0x018ae810u, 0x13121940u,
            0x56afe190u, 0xd38df194u, 0xdc1cd97du, 0x5e5c5f2eu, 0x018ae810u,
            0xdc1cd97du, 0x1cedc132u, 0x1cedc132u, 0x1cedc132u, 0x1cedc132u,
            0x1cedc132u, 0xdc1cd97du, 0xd38df194u, 0xdc1cd97du, 0xd38df194u,
            0x619b23b0u, 0x56afe190u, 0xf8b4303bu, 0x56afe190u, 0xf8b4303bu,
            0x6ab80afau, 0x6369f4b8u, 0x6369f4b8u, 0x6369f4b8u, 0x6369f4b8u,
            0x6369f4b8u, 0x00000000u, 0x6ab80afau, 0x56afe190u, 0x6ab80afau,
            0xb70ff4a4u, 0x6ab80afau, 0x63aa639du, 0x63aa639du, 0x63aa639du,
            0x63aa639du, 0x63aa639du, 0x619b23b0u, 0xdc1cd97du, 0x619b23b0u,
            0x5e5c5f2eu, 0x619b23b0u, 0xb70ff4a4u, 0x13121940u, 0x5e5c5f2eu,
            0x619b23b0u, 0x5e5c5f2eu, 0x5e5c5f2eu, 0x5e5c5f2eu, 0xb70ff4a4u,
            0x6ab80afau, 0xb70ff4a4u, 0x018ae810u, 0x619b23b0u, 0xdc1cd97du,
            0xdc1cd97du, 0x018ae810u, 0x13121940u, 0x6ab80afau, 0x56afe190u,
            0x56afe190u, 0x13121940u, 0xab1032fau, 0xab1032fau, 0xab1032fau,
            0xab1032fau, 0xab1032fau, 0xff0e7232u, 0xff0e7232u, 0xff0e7232u,
            0xff0e7232u, 0xff0e7232u, 0xb864880du, 0xb864880du, 0xb864880du,
            0xb864880du, 0xb864880du, 0xdc03c093u, 0xdc03c093u, 0xdc03c093u,
            0xdc03c093u, 0xdc03c093u, 0x56afe190u, 0x018ae810u, 0x13121940u,
            0x018ae810u, 0x56afe190u, 0xdc1cd97du, 0x1cedc132u, 0x1cedc132u,
            0x1cedc132u, 0xdc1cd97du, 0x1cedc132u, 0xb70ff4a4u, 0x018ae810u,
            0x13121940u, 0x1cedc132u, 0xb70ff4a4u, 0x13121940u, 0x5e5c5f2eu,
            0x619b23b0u, 0x5e5c5f2eu, 0x5e5c5f2eu, 0x5e5c5f2eu, 0xb70ff4a4u,
            0x6ab80afau, 0xb70ff4a4u, 0x6369f4b8u, 0x6369f4b8u, 0x6369f4b8u,
            0x6369f4b8u, 0x6369f4b8u, 0x00000000u, 0x63aa639du, 0x63aa639du,
            0x63aa639du, 0x63aa639du, 0x63aa639du, 0x6ab80afau, 0x6ab80afau,
            0x6ab80afau, 0x6ab80afau, 0x6ab80afau, 0x56afe190u, 0x1cedc132u,
            0x1cedc132u, 0x1cedc132u, 0xdc1cd97du, 0xdc1cd97du, 0x018ae810u,
            0x13121940u, 0x018ae810u, 0x56afe190u, 0x018ae810u, 0x13121940u,
            0x5e5c5f2eu
        },
        {0xb0, 0x23, 0x9b}
    },
    {
        "a._\\^", {}, 0x619b23b0u, {},
        {
            0xab1032fau, 0xab1032fau, 0xab1032fau, 0xab1032fau, 0xab1032fau,
            0xff0e7232u, 0xff0e7232u, 0xff0e7232u, 0xff0e7232u, 0xff0e7232u,
            0xb864880du, 0xb864880du, 0xb864880du, 0xb864880du, 0xb864880du,
            0xdc03c093u, 0xdc03c093u, 0xdc03c093u, 0xdc03c093u, 0xdc03c093u,
            0xdc1cd97du, 0x018ae810u, 0x13121940u, 0x018ae810u, 0x56afe190u,
            0x56afe190u, 0x1cedc132u, 0x1cedc132u, 0x1cedc132u, 0xdc1cd97du,
            0x1cedc132u, 0xb70ff4a4u, 0x018ae810u, 0x13121940u, 0x1cedc132u,
            0x018ae810u
        },
        {}
    }
};
NFS_COPY_ALIAS(data_008F48E8, group_008F48E8, 0);
NFS_COPY_ALIAS(data_008F5007, group_008F48E8, 1823);

NFS_COPY_DATA(0x008F5108)
Data_008F5108 NFS_COPY_NAME(data_008F5108) = {
    0x00000001u, {0x00800000u, 0x7e800000u, 0x3c000000u}
};

NFS_COPY_DATA(0x008F5360)
Data_008F5360 NFS_COPY_NAME(data_008F5360) = {
    {}, 0x01010000u, {},
    {
        0x3f800000u, 0x3f800000u, 0xc0966666u, 0x00000000u, 0x3fcccccdu,
        0xc0966666u, 0x00000000u, 0x3fcccccdu
    },
    {}, {0x41c00000u, 0x41c00000u, 0x3f000000u, 0x3f000000u}, {},
    {0x00002525u, 0x00006464u, 0x00000000u},
    {
        0x00000020u, 0x0000002eu, 0x0000002cu, 0x0000005fu, 0x00000040u,
        0x0000002du, 0x00000060u, 0x0000003du, 0x0000005bu, 0x0000005du,
        0x0000005cu, 0x0000003bu, 0x00000027u, 0x0000002fu, 0x0000003cu,
        0x0000003eu, 0x0000003fu, 0x0000003au, 0x00000022u, 0x0000007bu,
        0x0000007du, 0x0000007cu, 0x0000002bu, 0x00000028u, 0x00000029u,
        0x0000002au, 0x00000026u, 0x00000025u, 0x00000023u, 0x00000021u,
        0x0000007eu, 0x000000bfu, 0x000000a1u, 0x00000061u, 0x00000062u,
        0x00000063u
    }
};

// Preserve section alignment after moving the focus probe lane masks.
NFS_COPY_DATA(0x008F56A0)
static unsigned navigationMaskAlignment = 2u;

NFS_COPY_DATA(0x008F56A4)
NfsCodePtr NFS_COPY_NAME(data_008F56A4) = &nfs_code_5981376;

NFS_COPY_DATA(0x008F56C4)
uint32_t NFS_COPY_NAME(data_008F56C4) = 0x00000001u;

NFS_COPY_DATA(0x008F578C)
uint32_t NFS_COPY_NAME(data_008F578C) = 0xffffffffu;

NFS_COPY_DATA(0x008F5790)
Data_008F5790 NFS_COPY_NAME(data_008F5790) = {0x0005f370u, 0x0098967fu};

NFS_COPY_DATA(0x008F5798)
uint32_t NFS_COPY_NAME(data_008F5798) = 0xffffffffu;

NFS_COPY_DATA(0x008F579C)
NfsPtr NFS_COPY_NAME(data_008F579C) = rdata_008A2B80_ref;

NFS_COPY_DATA(0x008F57A0)
NfsPtr NFS_COPY_NAME(data_008F57A0) = rdata_008A2B74_ref;

NFS_COPY_DATA(0x008F57A4)
NfsPtr NFS_COPY_NAME(data_008F57A4) = rdata_008A2B64_ref;

NFS_COPY_DATA(0x008F57A8)
NfsPtr NFS_COPY_NAME(data_008F57A8) = rdata_008A2B58_ref;

NFS_COPY_DATA(0x008F57AC)
NfsPtr NFS_COPY_NAME(data_008F57AC) = rdata_008A2B48_ref;

// Preserve the old section alignment while the escape catalog lives with FEWideString.
NFS_COPY_DATA(0x008F5820)
static unsigned char escapeCatalogAlignment[8] = {0, 0, 0x80, 0, 0, 0, 0x80, 0x7e};

NFS_COPY_DATA(0x008F7ED4)
NfsPtr NFS_COPY_NAME(data_008F7ED4) = rdata_008A866C_ref;

NFS_COPY_DATA(0x008F8688)
Data_008F8688 NFS_COPY_NAME(data_008F8688) = {0x00000001u, rdata_008A92A8_ref};

NFS_COPY_DATA(0x008F9414)
Data_008F9414 NFS_COPY_NAME(data_008F9414) = {
    0x00000280u,
    {0x00000320u, 0x00000400u, 0x00000500u, 0x00000500u, 0x00000640u}
};

NFS_COPY_DATA(0x008F942C)
Data_008F942C NFS_COPY_NAME(data_008F942C) = {
    0x000001e0u, 0x00000258u, 0x00000300u, 0x000003c0u, 0x00000400u,
    0x000004b0u, 0x00000020u, 0x00000064u
};

NFS_COPY_DATA(0x008FAE44)
Data_008FAE44 NFS_COPY_NAME(data_008FAE44) = {0x01, {0x00, 0x00, 0x00}};

NFS_COPY_DATA(0x008FAE48)
uint32_t NFS_COPY_NAME(data_008FAE48) = 0x00000001u;

NFS_COPY_DATA(0x008FAE4C)
uint32_t NFS_COPY_NAME(data_008FAE4C) = 0x3f800000u;

using RecordFlagTailWords = uint32_t[3];
NFS_COPY_DATA(0x00902094)
RecordFlagTailWords NFS_COPY_NAME(data_00902094) = {
    0x00800000u, 0x7e800000u, 0x3c000000u
};

NFS_COPY_DATA(0x00904F94)
Data_00904F94 NFS_COPY_NAME(data_00904F94) = {
    0x00000190u, {0x00800000u, 0x7e800000u}, {0, 0, 0, 0x3c}
};

NFS_COPY_DATA(0x00905E24)
uint32_t NFS_COPY_NAME(data_00905E24) = 0x0000012cu;

NFS_COPY_DATA(0x00905E28)
uint32_t NFS_COPY_NAME(data_00905E28) = 0x3f000000u;

NFS_COPY_DATA(0x00905E2C)
uint32_t NFS_COPY_NAME(data_00905E2C) = 0xffffffffu;

NFS_COPY_DATA(0x00905E30)
NfsPtr NFS_COPY_NAME(data_00905E30) = rdata_0089B628_ref;

NFS_COPY_DATA(0x00905E34)
NfsPtr NFS_COPY_NAME(data_00905E34) = rdata_00890978_ref;

NFS_COPY_DATA(0x00905E38)
Data_00905E38 NFS_COPY_NAME(data_00905E38) = {
    0xffffffffu,
    {
        0x00000000u, 0x69241641u, 0x00000000u, 0x00000003u, 0x00000020u,
        0x00000021u, 0x00000022u
    },
    {},
    {
        0x00000001u, 0x00000000u, 0x00000004u, 0x00000002u, 0x00000001u,
        0x00000001u, 0x00000002u, 0x00000003u, 0x00000004u, 0x00000005u,
        0x00000006u, 0x00000007u, 0x00000008u, 0x00000000u, 0x73872468u
    }
};

NFS_COPY_DATA(0x00905EA0)
NfsPtr NFS_COPY_NAME(data_00905EA0) = bss_009B9E8D_ref + 0x13;

NFS_COPY_DATA(0x00905E9C)
NfsPtr NFS_COPY_NAME(data_00905E9C) = bss_009B9E8D_ref + 0x3;

NFS_COPY_DATA(0x00905EA4)
NfsPtr NFS_COPY_NAME(data_00905EA4) = rdata_0089FAC0_ref;

NFS_COPY_DATA(0x00905EA8)
NfsPtr NFS_COPY_NAME(data_00905EA8) = rdata_0089FAA8_ref;

NFS_COPY_DATA(0x00905EAC)
NfsPtr NFS_COPY_NAME(data_00905EAC) = rdata_0089FA70_ref;

NFS_COPY_DATA(0x00905EB0)
NfsPtr NFS_COPY_NAME(data_00905EB0) = rdata_0089F9F4_ref;

NFS_COPY_DATA(0x00905EB4)
NfsPtr NFS_COPY_NAME(data_00905EB4) = rdata_0089F8D0_ref;

NFS_COPY_DATA(0x00905EB8)
NfsPtr NFS_COPY_NAME(data_00905EB8) = rdata_0089F974_ref;

NFS_COPY_DATA(0x00905EBC)
NfsPtr NFS_COPY_NAME(data_00905EBC) = rdata_0089F948_ref;

NFS_COPY_DATA(0x00905EC0)
NfsPtr NFS_COPY_NAME(data_00905EC0) = rdata_0089F928_ref;

NFS_COPY_DATA(0x00905EC4)
NfsPtr NFS_COPY_NAME(data_00905EC4) = rdata_0089F9C8_ref;

NFS_COPY_DATA(0x00905EC8)
NfsPtr NFS_COPY_NAME(data_00905EC8) = rdata_0089F99C_ref;

NFS_COPY_DATA(0x00905ECC)
NfsPtr NFS_COPY_NAME(data_00905ECC) = rdata_0089F904_ref;

NFS_COPY_DATA(0x00905ED0)
NfsPtr NFS_COPY_NAME(data_00905ED0) = rdata_0089FA38_ref;

NFS_COPY_DATA(0x00905ED4)
NfsPtr NFS_COPY_NAME(data_00905ED4) = rdata_00890978_ref;

NFS_COPY_DATA(0x00905ED8)
Data_00905ED8 NFS_COPY_NAME(data_00905ED8) = {0x00000501u, 0xffffffffu};

NFS_COPY_DATA(0x0090612C)
Data_0090612C NFS_COPY_NAME(data_0090612C) = {
    0x00800000u, {0x7e800000u, 0x3c000000u},
    {
        rdata_008B724C_ref, rdata_008B7294_ref, rdata_008B72AC_ref,
        rdata_008B72A4_ref, rdata_008B729C_ref, rdata_008B7294_ref,
        rdata_008B728C_ref, rdata_008B7284_ref, rdata_008B727C_ref,
        rdata_008B7274_ref, rdata_008B726C_ref, rdata_008B7260_ref,
        rdata_008B7258_ref
    }
};

NFS_COPY_DATA(0x0090616C)
Data_0090616C NFS_COPY_NAME(data_0090616C) = {
    0x00000008u, 0x00000009u, 0x0000000au, 0x0000000bu, 0x0000000cu
};

NFS_COPY_DATA(0x00906180)
Data_00906180 NFS_COPY_NAME(data_00906180) = {
    0x00000017u, 0x0000003fu, 0x0000002cu, 0x00000042u, 0x0000003eu
};

NFS_COPY_DATA(0x00906194)
Data_00906194 NFS_COPY_NAME(data_00906194) = {
    0x00000001u, 0x00000002u, 0x00000003u, 0x00000004u, 0x00000005u,
    0x00000006u, 0x00000007u
};

NFS_COPY_DATA(0x009061B0)
Data_009061B0 NFS_COPY_NAME(data_009061B0) = {
    0x00000001u, 0x00000004u, 0x00000006u, 0x00000005u, 0x00000002u,
    0x00000000u, 0x00000003u
};

NFS_COPY_DATA(0x008F8708)
constinit frontend::StorageFeatureGates NFS_COPY_NAME(storageFeatureGates){1u, 1u, {1u, 0xffffffffu}};

NFS_COPY_ALIAS(data_008F8708, storageFeatureGates, 0);
NFS_COPY_ALIAS(data_008F870C, storageFeatureGates, 4);

// Front-end game room package, movie catalog, loading flag and language selection.
NFS_COPY_DATA(0x008F32B0)
NfsPtr NFS_COPY_NAME(data_008F32B0) = rdata_0089AE20_ref;

NFS_COPY_DATA(0x008F3814)
Data_008F3814 NFS_COPY_NAME(data_008F3814) = {
    0xffffffffu,
    {
        {rdata_0089AAD8_ref, 0x0000005au}, {rdata_0089AAC0_ref, 0x00000055u},
        {rdata_0089AAB0_ref, 0x00000050u}, {rdata_0089AA9C_ref, 0x0000004bu},
        {rdata_0089AA84_ref, 0x00000055u}, {rdata_0089AA68_ref, 0x00000055u},
        {rdata_0089AA50_ref, 0x00000055u}, {rdata_0089AA38_ref, 0x00000055u},
        {rdata_0089AA1C_ref, 0x00000055u}, {rdata_0089AA10_ref, 0x0000004bu},
        {rdata_0089A9FC_ref, 0x00000041u}, {rdata_0089A9E8_ref, 0x00000041u},
        {rdata_0089A9D4_ref, 0x00000041u}, {rdata_0089A9C0_ref, 0x00000041u},
        {rdata_0089A9AC_ref, 0x00000041u}, {rdata_0089A998_ref, 0x00000041u},
        {rdata_0089A984_ref, 0x00000041u}, {rdata_0089A970_ref, 0x00000041u},
        {rdata_0089A95C_ref, 0x00000041u}, {rdata_0089A948_ref, 0x00000041u},
        {rdata_0089A934_ref, 0x00000041u}, {rdata_0089A920_ref, 0x00000041u},
        {rdata_0089A90C_ref, 0x00000041u}, {rdata_0089A8F8_ref, 0x00000041u},
        {rdata_0089A8E4_ref, 0x00000041u}, {rdata_0089A8CC_ref, 0x0000007fu},
        {rdata_0089A8B4_ref, 0x0000007fu}, {rdata_0089A894_ref, 0x0000007fu},
        {rdata_0089A87C_ref, 0x0000007fu}, {rdata_0089A864_ref, 0x0000007fu},
        {rdata_0089A84C_ref, 0x0000007fu}, {rdata_0089A834_ref, 0x0000007fu},
        {rdata_0089A818_ref, 0x0000007fu}, {rdata_0089A800_ref, 0x0000007fu},
        {rdata_0089A7E8_ref, 0x0000007fu}, {rdata_0089A7D0_ref, 0x0000007fu},
        {rdata_0089A7B8_ref, 0x0000007fu}, {rdata_0089A7A0_ref, 0x0000007fu}
    }
};

NFS_COPY_DATA(0x008F3F38)
Data_008F3F38 NFS_COPY_NAME(data_008F3F38) = {
    0x01, {0x00, 0x00, 0x00}, 0x00000000u
};

NFS_COPY_DATA(0x008FB574)
uint32_t NFS_COPY_NAME(data_008FB574) = 0xffffffffu;

}  // namespace nfs::copy

namespace nfs::frontend {

NFS_COPY_DATA(0x008F3C44)
constinit std::uint32_t NFS_COPY_NAME(hudCustomizationIndex) = 0xffffffffu;
NFS_COPY_ALIAS(data_008F3C44, hudCustomizationIndex, 0);

}  // namespace nfs::frontend

namespace nfs::frontend {

NFS_COPY_DATA(0x008F7EE8)
constinit const char* NFS_COPY_NAME(loadingBootPackage) = loadingBootPackageText;
NFS_COPY_ALIAS(data_008F7EE8, loadingBootPackage, 0);

NFS_COPY_DATA(0x008F7EEC)
constinit const char* NFS_COPY_NAME(primaryLoadingPackage) = primaryLoadingPackageText;
NFS_COPY_ALIAS(data_008F7EEC, primaryLoadingPackage, 0);

}  // namespace nfs::frontend
