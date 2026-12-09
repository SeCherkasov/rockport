// .data: car.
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
#include "core/original_data/shared/text_tokens.h"
#include "game/car/render/nis_car_light_size.h"
#include "game/car/render/cop_light_flicker_tuning.h"
#include "game/car/original_data/objects.h"
#include "game/car/parts/car_part_cull_angles.h"
#include "game/car/render/car_light_definitions.h"
#include "game/car/render/road_noise_shape.h"
#include "game/car/vehicles/helicopter_acceleration_tuning.h"

namespace nfs::copy {

NFS_COPY_REF(carUpgradeWeights);
NFS_COPY_REF(data_008F8AB4);
NFS_COPY_REF(data_008F8B5F);
NFS_COPY_REF(data_008F8D48);
NFS_COPY_REF(data_008F8D9C);
NFS_COPY_REF(bodyFieldToken);
NFS_COPY_REF(rdata_008B2FFF);
NFS_COPY_REF(rdata_008B3028);
NFS_COPY_REF(rdata_008B304C);
NFS_COPY_REF(rdata_008B3074);
NFS_COPY_REF(rdata_008B3090);
NFS_COPY_REF(rdata_008B30B4);
NFS_COPY_REF(rdata_008B30D0);
NFS_COPY_REF(rdata_008B30E8);
NFS_COPY_REF(rdata_008B3110);
NFS_COPY_REF(rdata_008B3134);
NFS_COPY_REF(rdata_008B3154);
NFS_COPY_REF(rdata_008B317C);
NFS_COPY_REF(rdata_008B31AC);
NFS_COPY_REF(rdata_008B31D4);
NFS_COPY_REF(rdata_008B31F8);
NFS_COPY_REF(rdata_008B321C);
NFS_COPY_REF(rdata_008B3244);
NFS_COPY_REF(rdata_008B326C);
NFS_COPY_REF(rdata_008B3298);
NFS_COPY_REF(rdata_008B32B8);
NFS_COPY_REF(rdata_008B32E0);
NFS_COPY_REF(rdata_008B3308);
NFS_COPY_REF(rdata_008B3334);
NFS_COPY_REF(rdata_008B3354);
NFS_COPY_REF(rdata_008B337C);
NFS_COPY_REF(rdata_008B339C);
NFS_COPY_REF(rdata_008B33BC);
NFS_COPY_REF(rdata_008B33DC);
NFS_COPY_REF(rdata_008B33FC);
NFS_COPY_REF(rdata_008B3420);
NFS_COPY_REF(rdata_008B3444);
NFS_COPY_REF(rdata_008B346C);
NFS_COPY_REF(rdata_008B3494);
NFS_COPY_REF(rdata_008B34BC);
NFS_COPY_REF(rdata_008B34E4);
NFS_COPY_REF(rdata_008B3510);
NFS_COPY_REF(rdata_008B3530);
NFS_COPY_REF(rdata_008B3554);
NFS_COPY_REF(rdata_008B357C);
NFS_COPY_REF(rdata_008B35A0);
NFS_COPY_REF(rdata_008B35C4);
NFS_COPY_REF(rdata_008B35E8);
NFS_COPY_REF(rdata_008B3610);
NFS_COPY_REF(rdata_008B3638);
NFS_COPY_REF(rdata_008B3654);
NFS_COPY_REF(rdata_008B3670);
NFS_COPY_REF(rdata_008B3694);
NFS_COPY_REF(rdata_008B36B8);
NFS_COPY_REF(rdata_008B36D8);
NFS_COPY_REF(rdata_008B36F8);
NFS_COPY_REF(rdata_008B371C);
NFS_COPY_REF(rdata_008B3740);
NFS_COPY_REF(rdata_008B3760);
NFS_COPY_REF(rdata_008B3768);
NFS_COPY_REF(rdata_008B377C);
NFS_COPY_REF(rdata_008B3780);
NFS_COPY_REF(rdata_008B3798);
NFS_COPY_REF(rdata_008B37AC);
NFS_COPY_REF(rdata_008B37C0);
NFS_COPY_REF(rdata_008B37CC);
NFS_COPY_REF(rdata_008B37D8);
NFS_COPY_REF(rdata_008B37F4);
NFS_COPY_REF(rdata_008B3810);
NFS_COPY_REF(rdata_008B382C);
NFS_COPY_REF(rdata_008B3848);
NFS_COPY_REF(rdata_008B3864);
NFS_COPY_REF(rdata_008B3880);
NFS_COPY_REF(rdata_008B389C);
NFS_COPY_REF(rdata_008B38B8);
NFS_COPY_REF(rdata_008B38D0);
NFS_COPY_REF(rdata_008B38E8);
NFS_COPY_REF(rdata_008B3900);
NFS_COPY_REF(rdata_008B3918);
NFS_COPY_REF(rdata_008B3930);
NFS_COPY_REF(rdata_008B3948);
NFS_COPY_REF(rdata_008B3960);
NFS_COPY_REF(rdata_008B3978);
NFS_COPY_REF(rdata_008B3990);
NFS_COPY_REF(rdata_008B39A8);
NFS_COPY_REF(rdata_008B39C0);
NFS_COPY_REF(rdata_008B39D8);
NFS_COPY_REF(rdata_008B39F0);
NFS_COPY_REF(rdata_008B3A08);
NFS_COPY_REF(rdata_008B3A20);
NFS_COPY_REF(rdata_008B3A38);
NFS_COPY_REF(rdata_008B3A50);
NFS_COPY_REF(rdata_008B3A68);
NFS_COPY_REF(rdata_008B3A80);
NFS_COPY_REF(rdata_008B3A98);
NFS_COPY_REF(rdata_008B3AB0);
NFS_COPY_REF(rdata_008B3AC8);
NFS_COPY_REF(rdata_008B3AE0);
NFS_COPY_REF(rdata_008B3AF8);
NFS_COPY_REF(rdata_008B3B10);
NFS_COPY_REF(rdata_008B3B28);
NFS_COPY_REF(rdata_008B3B40);
NFS_COPY_REF(rdata_008B3B58);
NFS_COPY_REF(rdata_008B3B70);
NFS_COPY_REF(rdata_008B3B88);
NFS_COPY_REF(rdata_008B3BA0);
NFS_COPY_REF(rdata_008B3BB8);
NFS_COPY_REF(rdata_008B3BD0);
NFS_COPY_REF(rdata_008B3BE8);
NFS_COPY_REF(rdata_008B3C00);
NFS_COPY_REF(rdata_008B3C18);
NFS_COPY_REF(rdata_008B3C30);
NFS_COPY_REF(rdata_008B3C48);
NFS_COPY_REF(rdata_008B3C60);
NFS_COPY_REF(rdata_008B3C78);
NFS_COPY_REF(rdata_008B3C88);
NFS_COPY_REF(rdata_008B3C98);
NFS_COPY_REF(rdata_008B3CA8);
NFS_COPY_REF(rdata_008B3CB8);
NFS_COPY_REF(rdata_008B3CC4);
NFS_COPY_REF(rdata_008B3CD4);
NFS_COPY_REF(rdata_008B3CE0);
NFS_COPY_REF(rdata_008B3D00);
NFS_COPY_REF(rdata_008B3D20);
NFS_COPY_REF(rdata_008B3D40);
NFS_COPY_REF(rdata_008B3D5C);
NFS_COPY_REF(rdata_008B3D7C);
NFS_COPY_REF(rdata_008B3D9C);
NFS_COPY_REF(rdata_008B3DAC);
NFS_COPY_REF(rdata_008B3DB4);
NFS_COPY_REF(rdata_008B3DC0);
NFS_COPY_REF(rdata_008B3DCC);
NFS_COPY_REF(rdata_008B3DD8);
NFS_COPY_REF(rdata_008B3DE4);
NFS_COPY_REF(rdata_008B3DEC);
NFS_COPY_REF(rdata_008B3DF4);
NFS_COPY_REF(rdata_008B3E00);
NFS_COPY_REF(rdata_008B3E0C);
NFS_COPY_REF(rdata_008B3E18);
NFS_COPY_REF(rdata_008B3E24);
NFS_COPY_REF(rdata_008B3E30);
NFS_COPY_REF(rdata_008B3E3C);
NFS_COPY_REF(rdata_008B3E48);
NFS_COPY_REF(rdata_008B3E54);
NFS_COPY_REF(rdata_008B3E60);
NFS_COPY_REF(rdata_008B3E6C);
NFS_COPY_REF(rdata_008B3E80);
NFS_COPY_REF(rdata_008B3E94);
NFS_COPY_REF(rdata_008B3EA4);
NFS_COPY_REF(rdata_008B3EB8);
NFS_COPY_REF(rdata_008B3ECC);
NFS_COPY_REF(rdata_008B3EDC);
NFS_COPY_REF(rdata_008B3EF4);
NFS_COPY_REF(rdata_008B3EFC);
NFS_COPY_REF(rdata_008B3F04);
NFS_COPY_REF(rdata_008B3F18);
NFS_COPY_REF(rdata_008B3F30);
NFS_COPY_REF(rdata_008B3F40);
NFS_COPY_REF(rdata_008B3F58);
NFS_COPY_REF(rdata_008B3F6C);
NFS_COPY_REF(rdata_008B3F78);
NFS_COPY_REF(rdata_008B3F8C);
NFS_COPY_REF(rdata_008B3FA0);
NFS_COPY_REF(rdata_008B3FAC);
NFS_COPY_REF(rdata_008B3FC0);
NFS_COPY_REF(rdata_008B3FD8);
NFS_COPY_REF(rdata_008B3FE8);
NFS_COPY_REF(rdata_008B4000);
NFS_COPY_REF(rdata_008B4010);
NFS_COPY_REF(rdata_008B401C);
NFS_COPY_REF(rdata_008B402C);
NFS_COPY_REF(rdata_008B4040);
NFS_COPY_REF(rdata_008B4054);
NFS_COPY_REF(rdata_008B4060);
NFS_COPY_REF(rdata_008B4078);
NFS_COPY_REF(rdata_008B408C);
NFS_COPY_REF(rdata_008B40A8);
NFS_COPY_REF(rdata_008B40C4);
NFS_COPY_REF(rdata_008B40E0);
NFS_COPY_REF(rdata_008B40F8);
NFS_COPY_REF(rdata_008B410C);
NFS_COPY_REF(rdata_008B411C);
NFS_COPY_REF(rdata_008B4134);
NFS_COPY_REF(rdata_008B4148);
NFS_COPY_REF(rdata_008B415C);
NFS_COPY_REF(rdata_008B4170);
NFS_COPY_REF(rdata_008B417C);
NFS_COPY_REF(rdata_008B4194);
NFS_COPY_REF(rdata_008B41AC);
NFS_COPY_REF(rdata_008B41C4);
NFS_COPY_REF(rdata_008B41DC);
NFS_COPY_REF(rdata_008B41F0);
NFS_COPY_REF(rdata_008B4204);
NFS_COPY_REF(rdata_008B4218);
NFS_COPY_REF(rdata_008B4224);
NFS_COPY_REF(rdata_008B4238);
NFS_COPY_REF(rdata_008B586C);

NFS_COPY_DATA(0x008EE4C0)
Data_008EE4C0 NFS_COPY_NAME(data_008EE4C0) = {
    0x00000001u, {0x00800000u, 0x7e800000u, 0x00000000u}
};

NFS_COPY_DATA(0x008F8760)
Data_008F8760 NFS_COPY_NAME(data_008F8760) = {0.2f, {0x41000000u, 0x40000000u}};

NFS_COPY_DATA(0x008F8928)
CarUpgradeWeights NFS_COPY_NAME(carUpgradeWeights) = {{
    {0.25f, 1.5f, 0.25f}, {0.0f, 0.5f, 0.0f}, {0.25f, 1.0f, 0.2f},
    {1.0f, 0.0f, 0.75f}, {0.5f, 0.0f, 1.0f}, {0.25f, 0.0f, 1.25f},
    {0.25f, 0.0f, 1.5f}, {0.0f, 0.909f, 1.045f}, {1.09f, 1.09f, 1.09f},
    {1.09f, 1.09f, 1.045f}, {1.0f, 1.0f, 0.833f}, {0.958f, 1.008f, 1.0167f},
    {1.033f, 1.033f, 1.033f}, {1.0167f, 1.0f, 1.0f}
}};
NFS_COPY_ALIAS(data_008F8928, carUpgradeWeights, 0);

NFS_COPY_DATA(0x008F89D0)
float NFS_COPY_NAME(data_008F89D0) = 0.5f;

NFS_COPY_DATA(0x008F89D4)
float NFS_COPY_NAME(data_008F89D4) = 0.4f;

NFS_COPY_DATA(0x008F89D8)
float NFS_COPY_NAME(data_008F89D8) = 2.0f;

NFS_COPY_DATA(0x008F89DC)
float NFS_COPY_NAME(data_008F89DC) = -0.1f;

NFS_COPY_DATA(0x008F8AB4)
Group_008F8AB4 NFS_COPY_NAME(group_008F8AB4) = {
    {
        1.45f,
        {
            0x42340000u, 0x42200000u, 0x41a00000u, 0x41200000u, 0x40b00000u,
            0x40900000u, 0x40500000u, 0x4039999au, 0x4039999au, 0x4039999au,
            0x4039999au, 0x3f800000u, 0x3f800000u, 0x3f8ccccdu, 0x3f99999au,
            0x3fa00000u, 0x3faccccdu, 0x3f800000u, 0x3f800000u, 0x3f800000u,
            0x3f0f5c29u, 0x3f000000u, 0x3eb33333u, 0x3e99999au, 0x3e99999au,
            0x3e99999au, 0x3e99999au, 0x42340000u, 0x41700000u, 0x41300000u,
            0x41000000u, 0x40e00000u, 0x40e00000u, 0x40e00000u, 0x40e00000u,
            0x40e00000u, 0x40e00000u, 0x3f800000u, 0x3f866666u, 0x3f8ccccdu,
            0x3fc00000u
        },
        {0xcd, 0xcc, 0x0c}
    },
    {
        "@ffF@", {0x00, 0x80, 0x3f},
        {
            0x3f866666u, 0x3f8ccccdu, 0x3f99999au, 0x3fa66666u, 0x3fb33333u,
            0x00000000u, 0xbf800000u, 0xbf3645a2u, 0xbee7ef9eu, 0xbe9b22d1u,
            0xbe5d2f1bu, 0xbe178d50u, 0xbded9168u, 0xbda3d70au, 0xbd79db23u,
            0xbd0b4396u, 0x00000000u, 0x3d0b4396u, 0x3d79db23u, 0x3da3d70au,
            0x3ded9168u, 0x3e178d50u, 0x3e5d2f1bu, 0x3e9b22d1u, 0x3ee7ef9eu,
            0x3f3645a2u, 0x3f800000u, 0x00000000u, 0xbf800000u, 0xbf3c6a7fu,
            0xbf0ac083u, 0xbecccccdu, 0xbe958106u, 0xbe5b22d1u, 0xbe23d70au,
            0xbdfbe76du, 0xbd9fbe77u, 0xbd1374bcu, 0x00000000u, 0x3d1374bcu,
            0x3d9fbe77u, 0x3dfbe76du, 0x3e23d70au, 0x3e5b22d1u, 0x3e958106u,
            0x3ecccccdu, 0x3f0ac083u, 0x3f3c6a7fu, 0x3f800000u, 0x00000000u,
            0xbf800000u, 0xbf4ccccdu, 0xbf1d70a4u, 0xbef74bc7u, 0xbec6a7f0u,
            0xbe9374bcu, 0xbe6147aeu, 0xbe24dd2fu, 0xbde353f8u, 0xbd6978d5u,
            0x00000000u, 0x3d6978d5u, 0x3de353f8u, 0x3e24dd2fu, 0x3e6147aeu,
            0x3e9374bcu, 0x3ec6a7f0u, 0x3ef74bc7u, 0x3f1d70a4u, 0x3f4ccccdu,
            0x3f800000u, 0x00000000u, 0xbf800000u, 0xbf800000u, 0xbf3020c5u,
            0xbefbe76du, 0xbea353f8u, 0xbe6978d5u, 0xbe23d70au, 0xbdfbe76du,
            0xbdae147bu, 0xbd4ccccdu, 0x00000000u, 0x3d4ccccdu, 0x3dae147bu,
            0x3dfbe76du, 0x3e23d70au, 0x3e6978d5u, 0x3ea353f8u, 0x3efbe76du,
            0x3f3020c5u, 0x3f800000u, 0x3f800000u, 0x00000000u, 0x3f800000u,
            0x40a00000u, 0x3f4ccccdu, 0x41100000u, 0x3f666666u, 0x4149999au,
            0x3f553f7du, 0x4188cccdu, 0x3f3851ecu
        },
        {0x00, 0x00, 0xc8}
    },
    {0x41, 0x3f266666u, 0.5f}
};
NFS_COPY_ALIAS(data_008F8AB4, group_008F8AB4, 0);
NFS_COPY_ALIAS(data_008F8B5F, group_008F8AB4, 171);
NFS_COPY_ALIAS(data_008F8D07, group_008F8AB4, 595);

NFS_COPY_DATA(0x008F8D10)
float NFS_COPY_NAME(data_008F8D10) = 0.5f;

NFS_COPY_DATA(0x008F8D14)
float NFS_COPY_NAME(data_008F8D14) = 1.0f;

NFS_COPY_DATA(0x008F8D18)
float NFS_COPY_NAME(data_008F8D18) = 20.0f;

NFS_COPY_DATA(0x008F8D1C)
uint32_t NFS_COPY_NAME(data_008F8D1C) = 0x40000000u;

NFS_COPY_DATA(0x008F8D20)
int32_t NFS_COPY_NAME(data_008F8D20) = 6;

NFS_COPY_DATA(0x008F8D24)
float NFS_COPY_NAME(data_008F8D24) = 0.5f;

NFS_COPY_DATA(0x008F8D28)
float NFS_COPY_NAME(data_008F8D28) = 1.0f;

NFS_COPY_DATA(0x008F8D2C)
float NFS_COPY_NAME(data_008F8D2C) = 20.0f;

NFS_COPY_DATA(0x008F8D30)
float NFS_COPY_NAME(data_008F8D30) = 0.3f;

NFS_COPY_DATA(0x008F8D34)
float NFS_COPY_NAME(data_008F8D34) = 80.0f;

NFS_COPY_DATA(0x008F8D9C)
Data_008F8D9C NFS_COPY_NAME(data_008F8D9C) = {
    20.0f,
    {
        {-10.0f, 1.0f}, {-7.5f, 0.96f}, {-3.5f, 0.925f}, {-0.3f, 0.875f},
        {-0.05f, 0.0f}
    }
};

NFS_COPY_DATA(0x008F8DC8)
float NFS_COPY_NAME(data_008F8DC8) = 300.0f;

NFS_COPY_DATA(0x008F8DF4)
Data_008F8DF4 NFS_COPY_NAME(data_008F8DF4) = {
    0x0000000au, 0.0f, 0x3f800000u, 9.0f, carUpgradeWeights_ref + 0x58
};

NFS_COPY_DATA(0x008F8E08)
Data_008F8E08 NFS_COPY_NAME(data_008F8E08) = {
    0x0000000au, 0.0f, 0x3f800000u, 9.0f, carUpgradeWeights_ref + 0x80
};

NFS_COPY_DATA(0x008F8EE0)
Data_008F8EE0 NFS_COPY_NAME(data_008F8EE0) = {
    0x00000015u, -1.0f, 0x3f800000u, 10.0f, data_008F8B5F_ref + 0x21,
    {0x00000015u, 0xbf800000u, 0x3f800000u, 0x41200000u},
    data_008F8B5F_ref + 0x79,
    {0x00000015u, 0xbf800000u, 0x3f800000u, 0x41200000u},
    data_008F8B5F_ref + 0xd1,
    {0x00000015u, 0xbf800000u, 0x3f800000u, 0x41200000u},
    data_008F8B5F_ref + 0x129
};

NFS_COPY_DATA(0x008F8F30)
Data_008F8F30 NFS_COPY_NAME(data_008F8F30) = {
    0x0000000au, 0.0f, 0x43200000u, 0.05625f, data_008F8AB4_ref + 0x8
};

NFS_COPY_DATA(0x008F8F44)
Data_008F8F44 NFS_COPY_NAME(data_008F8F44) = {
    0x0000000au, 0.0f, 0x43200000u, 0.05625f, data_008F8AB4_ref + 0x70
};

NFS_COPY_DATA(0x008F8F58)
Data_008F8F58 NFS_COPY_NAME(data_008F8F58) = {
    0x00000006u, 0.0f, 0x3f800000u, 5.0f, data_008F8AB4_ref + 0x30
};

NFS_COPY_DATA(0x008F8F6C)
Data_008F8F6C NFS_COPY_NAME(data_008F8F6C) = {
    0x0000000au, 0.0f, 0x43200000u, 0.05625f, data_008F8AB4_ref + 0x48
};

NFS_COPY_DATA(0x008F8F80)
Data_008F8F80 NFS_COPY_NAME(data_008F8F80) = {
    0x00000006u, 0.0f, 0x41200000u, 0.5f, data_008F8AB4_ref + 0x98
};

NFS_COPY_DATA(0x008F8F94)
Data_008F8F94 NFS_COPY_NAME(data_008F8F94) = {
    0x00000006u, 0.0f, 0x3f800000u, 5.0f, data_008F8B5F_ref + 0x5
};

NFS_COPY_DATA(0x008F8FA8)
Data_008F8FA8 NFS_COPY_NAME(data_008F8FA8) = {
    data_008F8B5F_ref + 0x17d, 0x00000006u
};

NFS_COPY_DATA(0x008F8FB0)
Data_008F8FB0 NFS_COPY_NAME(data_008F8FB0) = {
    0x0000000au, 0.0f, 0x3f800000u, 9.0f, data_008F8D48_ref + 0x10
};

NFS_COPY_DATA(0x008F8FD8)
Data_008F8FD8 NFS_COPY_NAME(data_008F8FD8) = {
    data_008F8D9C_ref + 0x4, 5
};

NFS_COPY_DATA(0x00903550)
uint32_t NFS_COPY_NAME(data_00903550) = 0x3f800000u;

NFS_COPY_DATA(0x009044D8)
Data_009044D8 NFS_COPY_NAME(data_009044D8) = {
    {
        {0u, rdata_008B4238_ref},
        {1u, rdata_008B4224_ref},
        {2u, rdata_008B4218_ref},
        {3u, rdata_008B4204_ref},
        {4u, rdata_008B41F0_ref},
        {5u, rdata_008B41DC_ref},
        {6u, rdata_008B41C4_ref},
        {7u, rdata_008B41AC_ref},
        {8u, rdata_008B4194_ref},
        {9u, rdata_008B417C_ref},
        {10u, rdata_008B4170_ref},
        {11u, rdata_008B415C_ref},
        {12u, rdata_008B4148_ref},
        {13u, rdata_008B4134_ref},
        {14u, rdata_008B411C_ref},
        {15u, rdata_008B410C_ref},
        {16u, rdata_008B40F8_ref},
        {17u, rdata_008B40E0_ref},
        {18u, rdata_008B40C4_ref},
        {19u, rdata_008B40A8_ref},
        {20u, rdata_008B408C_ref},
        {21u, rdata_008B4078_ref},
        {22u, rdata_008B4060_ref},
        {23u, bodyFieldToken_ref},
        {24u, rdata_008B4054_ref},
        {25u, rdata_008B4040_ref},
        {26u, rdata_008B402C_ref},
        {27u, rdata_008B401C_ref},
        {28u, rdata_008B4010_ref},
        {29u, rdata_008B4000_ref},
        {30u, rdata_008B3FE8_ref},
        {31u, rdata_008B3FD8_ref},
        {32u, rdata_008B3FC0_ref},
        {33u, rdata_008B3FAC_ref},
        {34u, rdata_008B3FA0_ref},
        {35u, rdata_008B3F8C_ref},
        {36u, rdata_008B3F78_ref},
        {37u, rdata_008B3F6C_ref},
        {38u, rdata_008B3F58_ref},
        {39u, rdata_008B3F40_ref},
        {40u, rdata_008B3F30_ref},
        {41u, rdata_008B3F18_ref},
        {42u, rdata_008B3F04_ref},
        {43u, rdata_008B3EFC_ref},
        {44u, rdata_008B3EF4_ref},
        {45u, rdata_008B3EDC_ref},
        {46u, rdata_008B3ECC_ref},
        {47u, rdata_008B3EB8_ref},
        {48u, rdata_008B3EA4_ref},
        {49u, rdata_008B3E94_ref},
        {50u, rdata_008B3E80_ref},
        {51u, rdata_008B3E6C_ref},
        {52u, rdata_008B3E60_ref},
        {53u, rdata_008B3E54_ref},
        {54u, rdata_008B3E48_ref},
        {55u, rdata_008B3E3C_ref},
        {56u, rdata_008B3E30_ref},
        {57u, rdata_008B3E24_ref},
        {58u, rdata_008B3E18_ref},
        {59u, rdata_008B3E0C_ref},
        {60u, rdata_008B3E00_ref},
        {61u, rdata_008B3DF4_ref},
        {62u, rdata_008B3DEC_ref},
        {63u, rdata_008B3DE4_ref},
        {64u, rdata_008B3DD8_ref},
        {65u, rdata_008B3DCC_ref},
        {66u, rdata_008B3DC0_ref},
        {67u, rdata_008B3DB4_ref},
        {68u, rdata_008B3DAC_ref},
        {69u, rdata_008B3D9C_ref},
        {70u, rdata_008B3D7C_ref},
        {71u, rdata_008B3D5C_ref},
        {72u, rdata_008B3D40_ref},
        {73u, rdata_008B3D20_ref},
        {74u, rdata_008B3D00_ref},
        {75u, rdata_008B3CE0_ref},
        {76u, rdata_008B3CD4_ref},
        {77u, rdata_008B3CC4_ref},
        {78u, rdata_008B3CB8_ref},
        {79u, rdata_008B3CA8_ref},
        {80u, rdata_008B3C98_ref},
        {81u, rdata_008B3C88_ref},
        {82u, rdata_008B3C78_ref},
        {83u, rdata_008B3C60_ref},
        {84u, rdata_008B3C48_ref},
        {85u, rdata_008B3C30_ref},
        {86u, rdata_008B3C18_ref},
        {87u, rdata_008B3C00_ref},
        {88u, rdata_008B3BE8_ref},
        {89u, rdata_008B3BD0_ref},
        {90u, rdata_008B3BB8_ref},
        {91u, rdata_008B3BA0_ref},
        {92u, rdata_008B3B88_ref},
        {93u, rdata_008B3B70_ref},
        {94u, rdata_008B3B58_ref},
        {95u, rdata_008B3B40_ref},
        {96u, rdata_008B3B28_ref},
        {97u, rdata_008B3B10_ref},
        {98u, rdata_008B3AF8_ref},
        {99u, rdata_008B3AE0_ref},
        {100u, rdata_008B3AC8_ref},
        {101u, rdata_008B3AB0_ref},
        {102u, rdata_008B3A98_ref},
        {103u, rdata_008B3A80_ref},
        {104u, rdata_008B3A68_ref},
        {105u, rdata_008B3A50_ref},
        {106u, rdata_008B3A38_ref},
        {107u, rdata_008B3A20_ref},
        {108u, rdata_008B3A08_ref},
        {109u, rdata_008B39F0_ref},
        {110u, rdata_008B39D8_ref},
        {111u, rdata_008B39C0_ref},
        {112u, rdata_008B39A8_ref},
        {113u, rdata_008B3990_ref},
        {114u, rdata_008B3978_ref},
        {115u, rdata_008B3960_ref},
        {116u, rdata_008B3948_ref},
        {117u, rdata_008B3930_ref},
        {118u, rdata_008B3918_ref},
        {119u, rdata_008B3900_ref},
        {120u, rdata_008B38E8_ref},
        {121u, rdata_008B38D0_ref},
        {122u, rdata_008B38B8_ref},
        {123u, rdata_008B389C_ref},
        {124u, rdata_008B3880_ref},
        {125u, rdata_008B3864_ref},
        {126u, rdata_008B3848_ref},
        {127u, rdata_008B382C_ref},
        {128u, rdata_008B3810_ref},
        {129u, rdata_008B37F4_ref},
        {130u, rdata_008B37D8_ref},
        {131u, rdata_008B37CC_ref},
        {132u, rdata_008B37C0_ref},
        {133u, rdata_008B37AC_ref},
        {134u, rdata_008B3798_ref},
        {135u, rdata_008B3780_ref},
        {136u, rdata_008B377C_ref},
        {137u, rdata_008B3768_ref},
        {138u, rdata_008B3760_ref}
    }
};
NFS_COPY_ALIAS(data_009044DC, data_009044D8, 4);

NFS_COPY_DATA(0x00904930)
Data_00904930 NFS_COPY_NAME(data_00904930) = {
    rdata_008B3740_ref, rdata_008B371C_ref, rdata_008B36F8_ref,
    rdata_008B36D8_ref, rdata_008B36B8_ref, rdata_008B3694_ref,
    rdata_008B3670_ref, rdata_008B3654_ref, rdata_008B3638_ref,
    rdata_008B3610_ref, rdata_008B35E8_ref, rdata_008B35C4_ref,
    rdata_008B35A0_ref, rdata_008B357C_ref, rdata_008B3554_ref,
    rdata_008B3530_ref, rdata_008B3510_ref, rdata_008B34E4_ref,
    rdata_008B34BC_ref, rdata_008B3494_ref, rdata_008B346C_ref,
    rdata_008B3444_ref, rdata_008B3420_ref, rdata_008B33FC_ref,
    rdata_008B33DC_ref, rdata_008B33BC_ref, rdata_008B339C_ref,
    rdata_008B337C_ref, rdata_008B3354_ref, rdata_008B3334_ref,
    rdata_008B3308_ref, rdata_008B32E0_ref, rdata_008B32B8_ref,
    rdata_008B3298_ref, rdata_008B326C_ref, rdata_008B3244_ref,
    rdata_008B321C_ref, rdata_008B31F8_ref, rdata_008B31D4_ref,
    rdata_008B31AC_ref, rdata_008B317C_ref, rdata_008B3154_ref,
    rdata_008B3134_ref, rdata_008B3110_ref, rdata_008B30E8_ref,
    rdata_008B30D0_ref, rdata_008B30B4_ref, rdata_008B3090_ref,
    rdata_008B3074_ref, rdata_008B304C_ref, rdata_008B3028_ref,
    rdata_008B2FFF_ref + 0x1
};

NFS_COPY_DATA(0x00904F38)
uint32_t NFS_COPY_NAME(data_00904F38) = 0x00000001u;

NFS_COPY_DATA(0x00904F3C)
Data_00904F3C NFS_COPY_NAME(data_00904F3C) = {
    0xdf, "\015\"{\015", {}, 0x00000014u
};

NFS_COPY_DATA(0x00904F48)
uint32_t NFS_COPY_NAME(data_00904F48) = 0x00000012u;

NFS_COPY_DATA(0x00904F4C)
uint32_t NFS_COPY_NAME(data_00904F4C) = 0xe7e4ef49u;

NFS_COPY_DATA(0x00904F50)
Data_00904F50 NFS_COPY_NAME(data_00904F50) = {0x0000000fu, 0x00000016u};

NFS_COPY_DATA(0x00904F58)
uint32_t NFS_COPY_NAME(data_00904F58) = 0x00000011u;

NFS_COPY_DATA(0x00904F5C)
uint32_t NFS_COPY_NAME(data_00904F5C) = 0x4cdebfcau;

NFS_COPY_DATA(0x00904F60)
Data_00904F60 NFS_COPY_NAME(data_00904F60) = {0x00000010u, 0x00000017u};

NFS_COPY_DATA(0x00904F68)
uint32_t NFS_COPY_NAME(data_00904F68) = 0x00000013u;

NFS_COPY_DATA(0x00904F6C)
uint32_t NFS_COPY_NAME(data_00904F6C) = 0x60f8b13cu;

NFS_COPY_DATA(0x00904F70)
Data_00904F70 NFS_COPY_NAME(data_00904F70) = {0x00000011u, 0x00000018u};

NFS_COPY_DATA(0x00904F78)
uint32_t NFS_COPY_NAME(data_00904F78) = 0x00000014u;

NFS_COPY_DATA(0x00904F7C)
uint32_t NFS_COPY_NAME(data_00904F7C) = 0x0ab88f5du;

NFS_COPY_DATA(0x00904F80)
Data_00904F80 NFS_COPY_NAME(data_00904F80) = {
    0x00000012u, {0x00000019u, 0x0a155545u, 0x0a155545u, 0x0000000au}
};

// Part-slot startup fills rows 1..86; only BASE's name is present in .data.
NFS_COPY_DATA(0x009053E0)
CarPartSlotRows NFS_COPY_NAME(group_009053E0) = {
    {0u, reinterpret_cast<const char*>(rdata_008B4238_ref), 0u}
};
NFS_COPY_ALIAS(data_009053E0, group_009053E0, 0);
NFS_COPY_ALIAS(data_009053E4, group_009053E0, 4);
NFS_COPY_ALIAS(data_009053E8, group_009053E0, 8);
NFS_COPY_ALIAS(data_009053EC, group_009053E0, 12);
NFS_COPY_ALIAS(data_009053F0, group_009053E0, 16);
NFS_COPY_ALIAS(data_009053F4, group_009053E0, 20);
NFS_COPY_ALIAS(data_009053F8, group_009053E0, 24);
NFS_COPY_ALIAS(data_009053FC, group_009053E0, 28);
NFS_COPY_ALIAS(data_00905400, group_009053E0, 32);
NFS_COPY_ALIAS(data_00905404, group_009053E0, 36);
NFS_COPY_ALIAS(data_00905408, group_009053E0, 40);
NFS_COPY_ALIAS(data_0090540C, group_009053E0, 44);
NFS_COPY_ALIAS(data_00905410, group_009053E0, 48);
NFS_COPY_ALIAS(data_00905414, group_009053E0, 52);
NFS_COPY_ALIAS(data_00905418, group_009053E0, 56);
NFS_COPY_ALIAS(data_0090541C, group_009053E0, 60);
NFS_COPY_ALIAS(data_00905420, group_009053E0, 64);
NFS_COPY_ALIAS(data_00905424, group_009053E0, 68);
NFS_COPY_ALIAS(data_00905428, group_009053E0, 72);
NFS_COPY_ALIAS(data_0090542C, group_009053E0, 76);
NFS_COPY_ALIAS(data_00905430, group_009053E0, 80);
NFS_COPY_ALIAS(data_00905434, group_009053E0, 84);
NFS_COPY_ALIAS(data_00905438, group_009053E0, 88);
NFS_COPY_ALIAS(data_0090543C, group_009053E0, 92);
NFS_COPY_ALIAS(data_00905440, group_009053E0, 96);
NFS_COPY_ALIAS(data_00905444, group_009053E0, 100);
NFS_COPY_ALIAS(data_00905448, group_009053E0, 104);
NFS_COPY_ALIAS(data_0090544C, group_009053E0, 108);
NFS_COPY_ALIAS(data_00905450, group_009053E0, 112);
NFS_COPY_ALIAS(data_00905454, group_009053E0, 116);
NFS_COPY_ALIAS(data_00905458, group_009053E0, 120);
NFS_COPY_ALIAS(data_0090545C, group_009053E0, 124);
NFS_COPY_ALIAS(data_00905460, group_009053E0, 128);
NFS_COPY_ALIAS(data_00905464, group_009053E0, 132);
NFS_COPY_ALIAS(data_00905468, group_009053E0, 136);
NFS_COPY_ALIAS(data_0090546C, group_009053E0, 140);
NFS_COPY_ALIAS(data_00905470, group_009053E0, 144);
NFS_COPY_ALIAS(data_00905474, group_009053E0, 148);
NFS_COPY_ALIAS(data_00905478, group_009053E0, 152);
NFS_COPY_ALIAS(data_0090547C, group_009053E0, 156);
NFS_COPY_ALIAS(data_00905480, group_009053E0, 160);
NFS_COPY_ALIAS(data_00905484, group_009053E0, 164);
NFS_COPY_ALIAS(data_00905488, group_009053E0, 168);
NFS_COPY_ALIAS(data_0090548C, group_009053E0, 172);
NFS_COPY_ALIAS(data_00905490, group_009053E0, 176);
NFS_COPY_ALIAS(data_00905494, group_009053E0, 180);
NFS_COPY_ALIAS(data_00905498, group_009053E0, 184);
NFS_COPY_ALIAS(data_0090549C, group_009053E0, 188);
NFS_COPY_ALIAS(data_009054A0, group_009053E0, 192);
NFS_COPY_ALIAS(data_009054A4, group_009053E0, 196);
NFS_COPY_ALIAS(data_009054A8, group_009053E0, 200);
NFS_COPY_ALIAS(data_009054AC, group_009053E0, 204);
NFS_COPY_ALIAS(data_009054B0, group_009053E0, 208);
NFS_COPY_ALIAS(data_009054B4, group_009053E0, 212);
NFS_COPY_ALIAS(data_009054B8, group_009053E0, 216);
NFS_COPY_ALIAS(data_009054BC, group_009053E0, 220);
NFS_COPY_ALIAS(data_009054C0, group_009053E0, 224);
NFS_COPY_ALIAS(data_009054C4, group_009053E0, 228);
NFS_COPY_ALIAS(data_009054C8, group_009053E0, 232);
NFS_COPY_ALIAS(data_009054CC, group_009053E0, 236);
NFS_COPY_ALIAS(data_009054D0, group_009053E0, 240);
NFS_COPY_ALIAS(data_009054D4, group_009053E0, 244);
NFS_COPY_ALIAS(data_009054D8, group_009053E0, 248);
NFS_COPY_ALIAS(data_009054DC, group_009053E0, 252);
NFS_COPY_ALIAS(data_009054E0, group_009053E0, 256);
NFS_COPY_ALIAS(data_009054E4, group_009053E0, 260);
NFS_COPY_ALIAS(data_009054E8, group_009053E0, 264);
NFS_COPY_ALIAS(data_009054EC, group_009053E0, 268);
NFS_COPY_ALIAS(data_009054F0, group_009053E0, 272);
NFS_COPY_ALIAS(data_009054F4, group_009053E0, 276);
NFS_COPY_ALIAS(data_009054F8, group_009053E0, 280);
NFS_COPY_ALIAS(data_009054FC, group_009053E0, 284);
NFS_COPY_ALIAS(data_00905500, group_009053E0, 288);
NFS_COPY_ALIAS(data_00905504, group_009053E0, 292);
NFS_COPY_ALIAS(data_00905508, group_009053E0, 296);
NFS_COPY_ALIAS(data_0090550C, group_009053E0, 300);
NFS_COPY_ALIAS(data_00905510, group_009053E0, 304);
NFS_COPY_ALIAS(data_00905514, group_009053E0, 308);
NFS_COPY_ALIAS(data_00905518, group_009053E0, 312);
NFS_COPY_ALIAS(data_0090551C, group_009053E0, 316);
NFS_COPY_ALIAS(data_00905520, group_009053E0, 320);
NFS_COPY_ALIAS(data_00905524, group_009053E0, 324);
NFS_COPY_ALIAS(data_00905528, group_009053E0, 328);
NFS_COPY_ALIAS(data_0090552C, group_009053E0, 332);
NFS_COPY_ALIAS(data_00905530, group_009053E0, 336);
NFS_COPY_ALIAS(data_00905534, group_009053E0, 340);
NFS_COPY_ALIAS(data_00905538, group_009053E0, 344);
NFS_COPY_ALIAS(data_0090553C, group_009053E0, 348);
NFS_COPY_ALIAS(data_00905540, group_009053E0, 352);
NFS_COPY_ALIAS(data_00905544, group_009053E0, 356);
NFS_COPY_ALIAS(data_00905548, group_009053E0, 360);
NFS_COPY_ALIAS(data_0090554C, group_009053E0, 364);
NFS_COPY_ALIAS(data_00905550, group_009053E0, 368);
NFS_COPY_ALIAS(data_00905554, group_009053E0, 372);
NFS_COPY_ALIAS(data_00905558, group_009053E0, 376);
NFS_COPY_ALIAS(data_0090555C, group_009053E0, 380);
NFS_COPY_ALIAS(data_00905560, group_009053E0, 384);
NFS_COPY_ALIAS(data_00905564, group_009053E0, 388);
NFS_COPY_ALIAS(data_00905568, group_009053E0, 392);
NFS_COPY_ALIAS(data_0090556C, group_009053E0, 396);
NFS_COPY_ALIAS(data_00905570, group_009053E0, 400);
NFS_COPY_ALIAS(data_00905574, group_009053E0, 404);
NFS_COPY_ALIAS(data_00905578, group_009053E0, 408);
NFS_COPY_ALIAS(data_0090557C, group_009053E0, 412);
NFS_COPY_ALIAS(data_00905580, group_009053E0, 416);
NFS_COPY_ALIAS(data_00905584, group_009053E0, 420);
NFS_COPY_ALIAS(data_00905588, group_009053E0, 424);
NFS_COPY_ALIAS(data_0090558C, group_009053E0, 428);
NFS_COPY_ALIAS(data_00905590, group_009053E0, 432);
NFS_COPY_ALIAS(data_00905594, group_009053E0, 436);
NFS_COPY_ALIAS(data_00905598, group_009053E0, 440);
NFS_COPY_ALIAS(data_0090559C, group_009053E0, 444);
NFS_COPY_ALIAS(data_009055A0, group_009053E0, 448);
NFS_COPY_ALIAS(data_009055A4, group_009053E0, 452);
NFS_COPY_ALIAS(data_009055A8, group_009053E0, 456);
NFS_COPY_ALIAS(data_009055AC, group_009053E0, 460);
NFS_COPY_ALIAS(data_009055B0, group_009053E0, 464);
NFS_COPY_ALIAS(data_009055B4, group_009053E0, 468);
NFS_COPY_ALIAS(data_009055B8, group_009053E0, 472);
NFS_COPY_ALIAS(data_009055BC, group_009053E0, 476);
NFS_COPY_ALIAS(data_009055C0, group_009053E0, 480);
NFS_COPY_ALIAS(data_009055C4, group_009053E0, 484);
NFS_COPY_ALIAS(data_009055C8, group_009053E0, 488);
NFS_COPY_ALIAS(data_009055CC, group_009053E0, 492);
NFS_COPY_ALIAS(data_009055D0, group_009053E0, 496);
NFS_COPY_ALIAS(data_009055D4, group_009053E0, 500);
NFS_COPY_ALIAS(data_009055D8, group_009053E0, 504);
NFS_COPY_ALIAS(data_009055DC, group_009053E0, 508);
NFS_COPY_ALIAS(data_009055E0, group_009053E0, 512);
NFS_COPY_ALIAS(data_009055E4, group_009053E0, 516);
NFS_COPY_ALIAS(data_009055E8, group_009053E0, 520);
NFS_COPY_ALIAS(data_009055EC, group_009053E0, 524);
NFS_COPY_ALIAS(data_009055F0, group_009053E0, 528);
NFS_COPY_ALIAS(data_009055F4, group_009053E0, 532);
NFS_COPY_ALIAS(data_009055F8, group_009053E0, 536);
NFS_COPY_ALIAS(data_009055FC, group_009053E0, 540);
NFS_COPY_ALIAS(data_00905600, group_009053E0, 544);
NFS_COPY_ALIAS(data_00905604, group_009053E0, 548);
NFS_COPY_ALIAS(data_00905608, group_009053E0, 552);
NFS_COPY_ALIAS(data_0090560C, group_009053E0, 556);
NFS_COPY_ALIAS(data_00905610, group_009053E0, 560);
NFS_COPY_ALIAS(data_00905614, group_009053E0, 564);
NFS_COPY_ALIAS(data_00905618, group_009053E0, 568);
NFS_COPY_ALIAS(data_0090561C, group_009053E0, 572);
NFS_COPY_ALIAS(data_00905620, group_009053E0, 576);
NFS_COPY_ALIAS(data_00905624, group_009053E0, 580);
NFS_COPY_ALIAS(data_00905628, group_009053E0, 584);
NFS_COPY_ALIAS(data_0090562C, group_009053E0, 588);
NFS_COPY_ALIAS(data_00905630, group_009053E0, 592);
NFS_COPY_ALIAS(data_00905634, group_009053E0, 596);
NFS_COPY_ALIAS(data_00905638, group_009053E0, 600);
NFS_COPY_ALIAS(data_0090563C, group_009053E0, 604);
NFS_COPY_ALIAS(data_00905640, group_009053E0, 608);
NFS_COPY_ALIAS(data_00905644, group_009053E0, 612);
NFS_COPY_ALIAS(data_00905648, group_009053E0, 616);
NFS_COPY_ALIAS(data_0090564C, group_009053E0, 620);
NFS_COPY_ALIAS(data_00905650, group_009053E0, 624);
NFS_COPY_ALIAS(data_00905654, group_009053E0, 628);
NFS_COPY_ALIAS(data_00905658, group_009053E0, 632);
NFS_COPY_ALIAS(data_0090565C, group_009053E0, 636);
NFS_COPY_ALIAS(data_00905660, group_009053E0, 640);
NFS_COPY_ALIAS(data_00905664, group_009053E0, 644);
NFS_COPY_ALIAS(data_00905668, group_009053E0, 648);
NFS_COPY_ALIAS(data_0090566C, group_009053E0, 652);
NFS_COPY_ALIAS(data_00905670, group_009053E0, 656);
NFS_COPY_ALIAS(data_00905674, group_009053E0, 660);
NFS_COPY_ALIAS(data_00905678, group_009053E0, 664);
NFS_COPY_ALIAS(data_0090567C, group_009053E0, 668);
NFS_COPY_ALIAS(data_00905680, group_009053E0, 672);
NFS_COPY_ALIAS(data_00905684, group_009053E0, 676);
NFS_COPY_ALIAS(data_00905688, group_009053E0, 680);
NFS_COPY_ALIAS(data_0090568C, group_009053E0, 684);
NFS_COPY_ALIAS(data_00905690, group_009053E0, 688);
NFS_COPY_ALIAS(data_00905694, group_009053E0, 692);
NFS_COPY_ALIAS(data_00905698, group_009053E0, 696);
NFS_COPY_ALIAS(data_0090569C, group_009053E0, 700);
NFS_COPY_ALIAS(data_009056A0, group_009053E0, 704);
NFS_COPY_ALIAS(data_009056A4, group_009053E0, 708);
NFS_COPY_ALIAS(data_009056A8, group_009053E0, 712);
NFS_COPY_ALIAS(data_009056AC, group_009053E0, 716);
NFS_COPY_ALIAS(data_009056B0, group_009053E0, 720);
NFS_COPY_ALIAS(data_009056B4, group_009053E0, 724);
NFS_COPY_ALIAS(data_009056B8, group_009053E0, 728);
NFS_COPY_ALIAS(data_009056BC, group_009053E0, 732);
NFS_COPY_ALIAS(data_009056C0, group_009053E0, 736);
NFS_COPY_ALIAS(data_009056C4, group_009053E0, 740);
NFS_COPY_ALIAS(data_009056C8, group_009053E0, 744);
NFS_COPY_ALIAS(data_009056CC, group_009053E0, 748);
NFS_COPY_ALIAS(data_009056D0, group_009053E0, 752);
NFS_COPY_ALIAS(data_009056D4, group_009053E0, 756);
NFS_COPY_ALIAS(data_009056D8, group_009053E0, 760);
NFS_COPY_ALIAS(data_009056DC, group_009053E0, 764);
NFS_COPY_ALIAS(data_009056E0, group_009053E0, 768);
NFS_COPY_ALIAS(data_009056E4, group_009053E0, 772);
NFS_COPY_ALIAS(data_009056E8, group_009053E0, 776);
NFS_COPY_ALIAS(data_009056EC, group_009053E0, 780);
NFS_COPY_ALIAS(data_009056F0, group_009053E0, 784);
NFS_COPY_ALIAS(data_009056F4, group_009053E0, 788);
NFS_COPY_ALIAS(data_009056F8, group_009053E0, 792);
NFS_COPY_ALIAS(data_009056FC, group_009053E0, 796);
NFS_COPY_ALIAS(data_00905700, group_009053E0, 800);
NFS_COPY_ALIAS(data_00905704, group_009053E0, 804);
NFS_COPY_ALIAS(data_00905708, group_009053E0, 808);
NFS_COPY_ALIAS(data_0090570C, group_009053E0, 812);
NFS_COPY_ALIAS(data_00905710, group_009053E0, 816);
NFS_COPY_ALIAS(data_00905714, group_009053E0, 820);
NFS_COPY_ALIAS(data_00905718, group_009053E0, 824);
NFS_COPY_ALIAS(data_0090571C, group_009053E0, 828);
NFS_COPY_ALIAS(data_00905720, group_009053E0, 832);
NFS_COPY_ALIAS(data_00905724, group_009053E0, 836);
NFS_COPY_ALIAS(data_00905728, group_009053E0, 840);
NFS_COPY_ALIAS(data_0090572C, group_009053E0, 844);
NFS_COPY_ALIAS(data_00905730, group_009053E0, 848);
NFS_COPY_ALIAS(data_00905734, group_009053E0, 852);
NFS_COPY_ALIAS(data_00905738, group_009053E0, 856);
NFS_COPY_ALIAS(data_0090573C, group_009053E0, 860);
NFS_COPY_ALIAS(data_00905740, group_009053E0, 864);
NFS_COPY_ALIAS(data_00905744, group_009053E0, 868);
NFS_COPY_ALIAS(data_00905748, group_009053E0, 872);
NFS_COPY_ALIAS(data_0090574C, group_009053E0, 876);
NFS_COPY_ALIAS(data_00905750, group_009053E0, 880);
NFS_COPY_ALIAS(data_00905754, group_009053E0, 884);
NFS_COPY_ALIAS(data_00905758, group_009053E0, 888);
NFS_COPY_ALIAS(data_0090575C, group_009053E0, 892);
NFS_COPY_ALIAS(data_00905760, group_009053E0, 896);
NFS_COPY_ALIAS(data_00905764, group_009053E0, 900);
NFS_COPY_ALIAS(data_00905768, group_009053E0, 904);
NFS_COPY_ALIAS(data_0090576C, group_009053E0, 908);
NFS_COPY_ALIAS(data_00905770, group_009053E0, 912);
NFS_COPY_ALIAS(data_00905774, group_009053E0, 916);
NFS_COPY_ALIAS(data_00905778, group_009053E0, 920);
NFS_COPY_ALIAS(data_0090577C, group_009053E0, 924);
NFS_COPY_ALIAS(data_00905780, group_009053E0, 928);
NFS_COPY_ALIAS(data_00905784, group_009053E0, 932);
NFS_COPY_ALIAS(data_00905788, group_009053E0, 936);
NFS_COPY_ALIAS(data_0090578C, group_009053E0, 940);
NFS_COPY_ALIAS(data_00905790, group_009053E0, 944);
NFS_COPY_ALIAS(data_00905794, group_009053E0, 948);
NFS_COPY_ALIAS(data_00905798, group_009053E0, 952);
NFS_COPY_ALIAS(data_0090579C, group_009053E0, 956);
NFS_COPY_ALIAS(data_009057A0, group_009053E0, 960);
NFS_COPY_ALIAS(data_009057A4, group_009053E0, 964);
NFS_COPY_ALIAS(data_009057A8, group_009053E0, 968);
NFS_COPY_ALIAS(data_009057AC, group_009053E0, 972);
NFS_COPY_ALIAS(data_009057B0, group_009053E0, 976);
NFS_COPY_ALIAS(data_009057B4, group_009053E0, 980);
NFS_COPY_ALIAS(data_009057B8, group_009053E0, 984);
NFS_COPY_ALIAS(data_009057BC, group_009053E0, 988);
NFS_COPY_ALIAS(data_009057C0, group_009053E0, 992);
NFS_COPY_ALIAS(data_009057C4, group_009053E0, 996);
NFS_COPY_ALIAS(data_009057C8, group_009053E0, 1000);
NFS_COPY_ALIAS(data_009057CC, group_009053E0, 1004);
NFS_COPY_ALIAS(data_009057D0, group_009053E0, 1008);
NFS_COPY_ALIAS(data_009057D4, group_009053E0, 1012);
NFS_COPY_ALIAS(data_009057D8, group_009053E0, 1016);
NFS_COPY_ALIAS(data_009057DC, group_009053E0, 1020);
NFS_COPY_ALIAS(data_009057E0, group_009053E0, 1024);
NFS_COPY_ALIAS(data_009057E4, group_009053E0, 1028);
NFS_COPY_ALIAS(data_009057E8, group_009053E0, 1032);
NFS_COPY_ALIAS(data_009057EC, group_009053E0, 1036);
NFS_COPY_ALIAS(data_009057F0, group_009053E0, 1040);

NFS_COPY_DATA(0x009057F4)
uint32_t NFS_COPY_NAME(data_009057F4) = 0x00000042u;

NFS_COPY_DATA(0x009057F8)
NfsPtr NFS_COPY_NAME(data_009057F8) = rdata_008B586C_ref;

namespace {

// The copied symbol at 0x00905C10 starts in the last light record and
// continues through the following opaque bytes. Keep that whole view valid.
struct FollowingLightTableData {
    uint32_t word00;
    uint8_t reserved04[16];
    uint32_t words14[8];
    uint8_t reserved34[32];
    uint32_t words54[4];
    uint8_t reserved64[24];
    uint32_t words7C[3];
};

struct CarLightStorage {
    car::CarLightDefinition records[car::kCarLightDefinitionCount];
    FollowingLightTableData following;
};
static_assert(offsetof(CarLightStorage, following) == 0x2c0);
static_assert(offsetof(CarLightStorage, following) - 8 == 0x00905C10 - 0x00905958);
static_assert(sizeof(FollowingLightTableData) + 8 == sizeof(Data_00905C10));
static_assert(sizeof(CarLightStorage) == 0x00905CA0 - 0x00905958);

}  // namespace

NFS_COPY_DATA(0x00905958)
constinit CarLightStorage NFS_COPY_NAME(carLightDefinitionsStorage) = {
    {{1u, 0u, 0u, 0u, 0u, nullptr, 0u, 0u}},
    {
        0x01010000u, {},
        {
            0x3f800000u, 0x3f800000u, 0xc0966666u, 0x00000000u, 0x3fcccccdu,
            0xc0966666u, 0x00000000u, 0x3fcccccdu
        },
        {}, {0x41c00000u, 0x41c00000u, 0x3f000000u, 0x3f000000u}, {},
        {0x00002525u, 0x00006464u, 0x00000000u}
    }
};
NFS_COPY_ALIAS(data_00905958, carLightDefinitionsStorage, 0x0);
NFS_COPY_ALIAS(data_00905960, carLightDefinitionsStorage, 0x8);
NFS_COPY_ALIAS(data_00905964, carLightDefinitionsStorage, 0xc);
NFS_COPY_ALIAS(data_00905968, carLightDefinitionsStorage, 0x10);
NFS_COPY_ALIAS(data_0090596C, carLightDefinitionsStorage, 0x14);
NFS_COPY_ALIAS(data_00905970, carLightDefinitionsStorage, 0x18);
NFS_COPY_ALIAS(data_00905978, carLightDefinitionsStorage, 0x20);
NFS_COPY_ALIAS(data_00905980, carLightDefinitionsStorage, 0x28);
NFS_COPY_ALIAS(data_00905984, carLightDefinitionsStorage, 0x2c);
NFS_COPY_ALIAS(data_00905988, carLightDefinitionsStorage, 0x30);
NFS_COPY_ALIAS(data_0090598C, carLightDefinitionsStorage, 0x34);
NFS_COPY_ALIAS(data_00905990, carLightDefinitionsStorage, 0x38);
NFS_COPY_ALIAS(data_00905998, carLightDefinitionsStorage, 0x40);
NFS_COPY_ALIAS(data_009059A0, carLightDefinitionsStorage, 0x48);
NFS_COPY_ALIAS(data_009059A4, carLightDefinitionsStorage, 0x4c);
NFS_COPY_ALIAS(data_009059A8, carLightDefinitionsStorage, 0x50);
NFS_COPY_ALIAS(data_009059AC, carLightDefinitionsStorage, 0x54);
NFS_COPY_ALIAS(data_009059B0, carLightDefinitionsStorage, 0x58);
NFS_COPY_ALIAS(data_009059B8, carLightDefinitionsStorage, 0x60);
NFS_COPY_ALIAS(data_009059C0, carLightDefinitionsStorage, 0x68);
NFS_COPY_ALIAS(data_009059C4, carLightDefinitionsStorage, 0x6c);
NFS_COPY_ALIAS(data_009059C8, carLightDefinitionsStorage, 0x70);
NFS_COPY_ALIAS(data_009059CC, carLightDefinitionsStorage, 0x74);
NFS_COPY_ALIAS(data_009059D0, carLightDefinitionsStorage, 0x78);
NFS_COPY_ALIAS(data_009059D8, carLightDefinitionsStorage, 0x80);
NFS_COPY_ALIAS(data_009059E0, carLightDefinitionsStorage, 0x88);
NFS_COPY_ALIAS(data_009059E4, carLightDefinitionsStorage, 0x8c);
NFS_COPY_ALIAS(data_009059E8, carLightDefinitionsStorage, 0x90);
NFS_COPY_ALIAS(data_009059EC, carLightDefinitionsStorage, 0x94);
NFS_COPY_ALIAS(data_009059F0, carLightDefinitionsStorage, 0x98);
NFS_COPY_ALIAS(data_009059F8, carLightDefinitionsStorage, 0xa0);
NFS_COPY_ALIAS(data_00905A00, carLightDefinitionsStorage, 0xa8);
NFS_COPY_ALIAS(data_00905A04, carLightDefinitionsStorage, 0xac);
NFS_COPY_ALIAS(data_00905A08, carLightDefinitionsStorage, 0xb0);
NFS_COPY_ALIAS(data_00905A0C, carLightDefinitionsStorage, 0xb4);
NFS_COPY_ALIAS(data_00905A10, carLightDefinitionsStorage, 0xb8);
NFS_COPY_ALIAS(data_00905A18, carLightDefinitionsStorage, 0xc0);
NFS_COPY_ALIAS(data_00905A20, carLightDefinitionsStorage, 0xc8);
NFS_COPY_ALIAS(data_00905A24, carLightDefinitionsStorage, 0xcc);
NFS_COPY_ALIAS(data_00905A28, carLightDefinitionsStorage, 0xd0);
NFS_COPY_ALIAS(data_00905A2C, carLightDefinitionsStorage, 0xd4);
NFS_COPY_ALIAS(data_00905A30, carLightDefinitionsStorage, 0xd8);
NFS_COPY_ALIAS(data_00905A38, carLightDefinitionsStorage, 0xe0);
NFS_COPY_ALIAS(data_00905A40, carLightDefinitionsStorage, 0xe8);
NFS_COPY_ALIAS(data_00905A44, carLightDefinitionsStorage, 0xec);
NFS_COPY_ALIAS(data_00905A48, carLightDefinitionsStorage, 0xf0);
NFS_COPY_ALIAS(data_00905A4C, carLightDefinitionsStorage, 0xf4);
NFS_COPY_ALIAS(data_00905A50, carLightDefinitionsStorage, 0xf8);
NFS_COPY_ALIAS(data_00905A58, carLightDefinitionsStorage, 0x100);
NFS_COPY_ALIAS(data_00905A60, carLightDefinitionsStorage, 0x108);
NFS_COPY_ALIAS(data_00905A64, carLightDefinitionsStorage, 0x10c);
NFS_COPY_ALIAS(data_00905A68, carLightDefinitionsStorage, 0x110);
NFS_COPY_ALIAS(data_00905A6C, carLightDefinitionsStorage, 0x114);
NFS_COPY_ALIAS(data_00905A70, carLightDefinitionsStorage, 0x118);
NFS_COPY_ALIAS(data_00905A78, carLightDefinitionsStorage, 0x120);
NFS_COPY_ALIAS(data_00905A80, carLightDefinitionsStorage, 0x128);
NFS_COPY_ALIAS(data_00905A84, carLightDefinitionsStorage, 0x12c);
NFS_COPY_ALIAS(data_00905A88, carLightDefinitionsStorage, 0x130);
NFS_COPY_ALIAS(data_00905A8C, carLightDefinitionsStorage, 0x134);
NFS_COPY_ALIAS(data_00905A90, carLightDefinitionsStorage, 0x138);
NFS_COPY_ALIAS(data_00905A98, carLightDefinitionsStorage, 0x140);
NFS_COPY_ALIAS(data_00905AA0, carLightDefinitionsStorage, 0x148);
NFS_COPY_ALIAS(data_00905AA4, carLightDefinitionsStorage, 0x14c);
NFS_COPY_ALIAS(data_00905AA8, carLightDefinitionsStorage, 0x150);
NFS_COPY_ALIAS(data_00905AAC, carLightDefinitionsStorage, 0x154);
NFS_COPY_ALIAS(data_00905AB0, carLightDefinitionsStorage, 0x158);
NFS_COPY_ALIAS(data_00905AB8, carLightDefinitionsStorage, 0x160);
NFS_COPY_ALIAS(data_00905AC0, carLightDefinitionsStorage, 0x168);
NFS_COPY_ALIAS(data_00905AC4, carLightDefinitionsStorage, 0x16c);
NFS_COPY_ALIAS(data_00905AC8, carLightDefinitionsStorage, 0x170);
NFS_COPY_ALIAS(data_00905ACC, carLightDefinitionsStorage, 0x174);
NFS_COPY_ALIAS(data_00905AD0, carLightDefinitionsStorage, 0x178);
NFS_COPY_ALIAS(data_00905AD8, carLightDefinitionsStorage, 0x180);
NFS_COPY_ALIAS(data_00905AE0, carLightDefinitionsStorage, 0x188);
NFS_COPY_ALIAS(data_00905AE4, carLightDefinitionsStorage, 0x18c);
NFS_COPY_ALIAS(data_00905AE8, carLightDefinitionsStorage, 0x190);
NFS_COPY_ALIAS(data_00905AEC, carLightDefinitionsStorage, 0x194);
NFS_COPY_ALIAS(data_00905AF0, carLightDefinitionsStorage, 0x198);
NFS_COPY_ALIAS(data_00905AF8, carLightDefinitionsStorage, 0x1a0);
NFS_COPY_ALIAS(data_00905B00, carLightDefinitionsStorage, 0x1a8);
NFS_COPY_ALIAS(data_00905B04, carLightDefinitionsStorage, 0x1ac);
NFS_COPY_ALIAS(data_00905B08, carLightDefinitionsStorage, 0x1b0);
NFS_COPY_ALIAS(data_00905B0C, carLightDefinitionsStorage, 0x1b4);
NFS_COPY_ALIAS(data_00905B10, carLightDefinitionsStorage, 0x1b8);
NFS_COPY_ALIAS(data_00905B18, carLightDefinitionsStorage, 0x1c0);
NFS_COPY_ALIAS(data_00905B20, carLightDefinitionsStorage, 0x1c8);
NFS_COPY_ALIAS(data_00905B24, carLightDefinitionsStorage, 0x1cc);
NFS_COPY_ALIAS(data_00905B28, carLightDefinitionsStorage, 0x1d0);
NFS_COPY_ALIAS(data_00905B2C, carLightDefinitionsStorage, 0x1d4);
NFS_COPY_ALIAS(data_00905B30, carLightDefinitionsStorage, 0x1d8);
NFS_COPY_ALIAS(data_00905B38, carLightDefinitionsStorage, 0x1e0);
NFS_COPY_ALIAS(data_00905B40, carLightDefinitionsStorage, 0x1e8);
NFS_COPY_ALIAS(data_00905B44, carLightDefinitionsStorage, 0x1ec);
NFS_COPY_ALIAS(data_00905B48, carLightDefinitionsStorage, 0x1f0);
NFS_COPY_ALIAS(data_00905B4C, carLightDefinitionsStorage, 0x1f4);
NFS_COPY_ALIAS(data_00905B50, carLightDefinitionsStorage, 0x1f8);
NFS_COPY_ALIAS(data_00905B58, carLightDefinitionsStorage, 0x200);
NFS_COPY_ALIAS(data_00905B60, carLightDefinitionsStorage, 0x208);
NFS_COPY_ALIAS(data_00905B64, carLightDefinitionsStorage, 0x20c);
NFS_COPY_ALIAS(data_00905B68, carLightDefinitionsStorage, 0x210);
NFS_COPY_ALIAS(data_00905B6C, carLightDefinitionsStorage, 0x214);
NFS_COPY_ALIAS(data_00905B70, carLightDefinitionsStorage, 0x218);
NFS_COPY_ALIAS(data_00905B78, carLightDefinitionsStorage, 0x220);
NFS_COPY_ALIAS(data_00905B80, carLightDefinitionsStorage, 0x228);
NFS_COPY_ALIAS(data_00905B84, carLightDefinitionsStorage, 0x22c);
NFS_COPY_ALIAS(data_00905B88, carLightDefinitionsStorage, 0x230);
NFS_COPY_ALIAS(data_00905B8C, carLightDefinitionsStorage, 0x234);
NFS_COPY_ALIAS(data_00905B90, carLightDefinitionsStorage, 0x238);
NFS_COPY_ALIAS(data_00905B98, carLightDefinitionsStorage, 0x240);
NFS_COPY_ALIAS(data_00905BA0, carLightDefinitionsStorage, 0x248);
NFS_COPY_ALIAS(data_00905BA4, carLightDefinitionsStorage, 0x24c);
NFS_COPY_ALIAS(data_00905BA8, carLightDefinitionsStorage, 0x250);
NFS_COPY_ALIAS(data_00905BAC, carLightDefinitionsStorage, 0x254);
NFS_COPY_ALIAS(data_00905BB0, carLightDefinitionsStorage, 0x258);
NFS_COPY_ALIAS(data_00905BB8, carLightDefinitionsStorage, 0x260);
NFS_COPY_ALIAS(data_00905BC0, carLightDefinitionsStorage, 0x268);
NFS_COPY_ALIAS(data_00905BC4, carLightDefinitionsStorage, 0x26c);
NFS_COPY_ALIAS(data_00905BC8, carLightDefinitionsStorage, 0x270);
NFS_COPY_ALIAS(data_00905BCC, carLightDefinitionsStorage, 0x274);
NFS_COPY_ALIAS(data_00905BD0, carLightDefinitionsStorage, 0x278);
NFS_COPY_ALIAS(data_00905BD8, carLightDefinitionsStorage, 0x280);
NFS_COPY_ALIAS(data_00905BE0, carLightDefinitionsStorage, 0x288);
NFS_COPY_ALIAS(data_00905BE4, carLightDefinitionsStorage, 0x28c);
NFS_COPY_ALIAS(data_00905BE8, carLightDefinitionsStorage, 0x290);
NFS_COPY_ALIAS(data_00905BEC, carLightDefinitionsStorage, 0x294);
NFS_COPY_ALIAS(data_00905BF0, carLightDefinitionsStorage, 0x298);
NFS_COPY_ALIAS(data_00905BF8, carLightDefinitionsStorage, 0x2a0);
NFS_COPY_ALIAS(data_00905C00, carLightDefinitionsStorage, 0x2a8);
NFS_COPY_ALIAS(data_00905C04, carLightDefinitionsStorage, 0x2ac);
NFS_COPY_ALIAS(data_00905C08, carLightDefinitionsStorage, 0x2b0);
NFS_COPY_ALIAS(data_00905C0C, carLightDefinitionsStorage, 0x2b4);
NFS_COPY_ALIAS(data_00905C10, carLightDefinitionsStorage, 0x2b8);

NFS_COPY_DATA(0x00905CA0)
uint32_t NFS_COPY_NAME(data_00905CA0) = 0x00000053u;

NFS_COPY_DATA(0x00905CA4)
uint32_t NFS_COPY_NAME(data_00905CA4) = 0x0000005bu;

NFS_COPY_DATA(0x00905CA8)
uint32_t NFS_COPY_NAME(data_00905CA8) = 0x00000063u;

NFS_COPY_DATA(0x00905CAC)
Data_00905CAC NFS_COPY_NAME(data_00905CAC) = {
    0x00000064u,
    {
        0x00000065u, 0x00000066u, 0x00000067u, 0x00000068u, 0x0000006bu,
        0x0000006cu, 0x0000006du, 0x0000006eu, 0x0000006fu, 0x00000070u,
        0x00000073u, 0x0000007bu
    }
};

NFS_COPY_DATA(0x00905E20)
float NFS_COPY_NAME(data_00905E20) = 21.6723f;

NFS_COPY_DATA(0x009032F0)
constinit car::CarPartCullAngles NFS_COPY_NAME(carPartCullAngles){
    12000.0f, {1u, 1u, 2u, 4u, 8u, 16u}
};
NFS_COPY_ALIAS(data_009032F0, carPartCullAngles, 0);

NFS_COPY_DATA(0x009053D0)
::nfs::car::RoadNoiseShape NFS_COPY_NAME(data_009053D0) = {4.0f, 1.0f, 0.0f, 10.0f};

}  // namespace nfs::copy

namespace nfs::car {

NFS_COPY_DATA(0x008F8DCC)
constinit HelicopterAccelerationTuning NFS_COPY_NAME(helicopterAccelerationTuning) = {
    80.0f, 30.0f, 2.0f, {0x00800000u, 0x7e800000u}
};
NFS_COPY_ALIAS(data_008F8DCC, helicopterAccelerationTuning, 0);
NFS_COPY_ALIAS(data_008F8DD0, helicopterAccelerationTuning, 4);
NFS_COPY_ALIAS(data_008F8DD4, helicopterAccelerationTuning, 8);

NFS_COPY_DATA(0x00903534)
constinit float NFS_COPY_NAME(copLightFlickerMultiplier) = 12.0f;
NFS_COPY_ALIAS(data_00903534, copLightFlickerMultiplier, 0);

NFS_COPY_DATA(0x00903538)
constinit float NFS_COPY_NAME(copLightFlickerScale) = 1.5f;
NFS_COPY_ALIAS(data_00903538, copLightFlickerScale, 0);

NFS_COPY_DATA(0x0090353C)
constinit std::int32_t NFS_COPY_NAME(copLightFlickerPeriod) = 19;
NFS_COPY_ALIAS(data_0090353C, copLightFlickerPeriod, 0);

}  // namespace nfs::car

namespace nfs::car {

NFS_COPY_DATA(0x00903548)
constinit std::uint32_t NFS_COPY_NAME(nisCarLightSizeBits) = 0x3f800000u;
NFS_COPY_ALIAS(data_00903548, nisCarLightSizeBits, 0);

}  // namespace nfs::car
