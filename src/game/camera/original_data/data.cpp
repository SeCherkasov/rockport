// .data: camera.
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
#include "game/camera/controllers/camera_pose_block.h"
#include "game/camera/controllers/ice_manager_storage.h"
#include "game/camera/original_data/objects.h"

namespace nfs::copy {

NFS_COPY_REF(defaultCubicCameraPoses);
NFS_COPY_REF(data_008ED5C0);
NFS_COPY_REF(data_008ED5CB);
NFS_COPY_REF(data_008EE168);
NFS_COPY_REF(data_008EE1B0);

NFS_COPY_DATA(0x008ED454)
float NFS_COPY_NAME(cameraDriveBlendTime) = 2.0f;
NFS_COPY_ALIAS(data_008ED454, cameraDriveBlendTime, 0);

using DefaultCubicCameraPoses = ::nfs::camera::CameraPoseBlock[2];
static_assert(sizeof(DefaultCubicCameraPoses) == 0x160);
NFS_COPY_DATA(0x008ED460)
DefaultCubicCameraPoses NFS_COPY_NAME(defaultCubicCameraPoses) = {
    {{0.0f, 0.0f, 1.0f, 0.0f}, {}},
    {{0.0f, 0.0f, 0.5f, 0.0f}, {}}
};
NFS_COPY_ALIAS(data_008ED460, defaultCubicCameraPoses, 0);

NFS_COPY_DATA(0x008ED5C0)
Group_008ED5C0 NFS_COPY_NAME(group_008ED5C0) = {
    {"333\?333\?", {0x00, 0x80}},
    {
        "\?333\?", {},
        {
            0xbc23d70au, 0xbca3d70au, 0x3dcccccdu, 0x00000000u, 0xbdcccccdu,
            0xbdcccccdu, 0xbdcccccdu, 0x00000000u, 0x3e99999au, 0x3dcccccdu,
            0x3dcccccdu, 0x00000000u, 0xbdcccccdu, 0xbca3d70au
        },
        {}, {0xbd4ccccdu, 0xbdcccccdu}, {}, {0x3e4ccccdu, 0x3dcccccdu}, {},
        {
            0x3ecccccdu, 0x3ecccccdu, 0x3ecccccdu, 0x00000000u, 0x3f000000u,
            0x3f000000u, 0x3f000000u, 0x3f000000u
        },
        {},
        {
            0xbdcccccdu, 0xbdcccccdu, 0xbdcccccdu, 0x00000000u, 0x3e99999au,
            0x3dcccccdu, 0x3dcccccdu
        },
        {}, {0xbd4ccccdu, 0xbdcccccdu}, {}, {0x3e4ccccdu, 0x3dcccccdu}, {},
        {
            0x3e4ccccdu, 0x3e4ccccdu, 0x3e4ccccdu, 0x00000000u, 0x3fa00000u,
            0x3ecccccdu, 0x3f800000u, 0x3f4ccccdu, 0x3b83126fu, 0x3b83126fu
        },
        {},
        {
            0xbf800000u, 0xbf800000u, 0x3f800000u, 0x00000000u, 0x3f800000u,
            0x3f800000u, 0x3f800000u, 0x00000000u, 0xbf800000u
        },
        {},
        {
            0xbfa00000u, 0xbf800000u, 0xbf800000u, 0x00000000u, 0x3fc00000u,
            0x3f800000u, 0x3f800000u, 0x00000000u, 0xbf000000u
        },
        {},
        {
            0xc0000000u, 0x00000000u, 0xbf800000u, 0x00000000u, 0x40000000u,
            0x00000000u, 0x3f800000u, 0x00000000u, 0x3ecccccdu, 0x3ecccccdu,
            0x3ecccccdu, 0x00000000u, 0x3f400000u, 0x3e99999au, 0x3f000000u,
            0x3ecccccdu, 0x3b03126fu, 0x3b03126fu
        },
        {},
        {
            0xbf800000u, 0xbf800000u, 0x3f800000u, 0x00000000u, 0x3f800000u,
            0x3f800000u, 0x3f800000u, 0x00000000u, 0xbf400000u
        },
        {},
        {
            0xbf800000u, 0xbf800000u, 0xbf800000u, 0x00000000u, 0x3f800000u,
            0x3f800000u, 0x3f800000u, 0x00000000u, 0xbe4ccccdu
        },
        {},
        {
            0xbf000000u, 0x00000000u, 0xbf800000u, 0x00000000u, 0x3f000000u,
            0x00000000u, 0x3f800000u, 0x00000000u, 0x3e4ccccdu, 0x3e4ccccdu,
            0x3e4ccccdu, 0x00000000u, 0x3fa00000u, 0x3ecccccdu, 0x3f800000u,
            0x3f4ccccdu, 0x3ba3d70au, 0x3ba3d70au
        },
        {},
        {
            0xbf800000u, 0xbf800000u, 0x3f800000u, 0x00000000u, 0x3f800000u,
            0x3f800000u, 0x3f800000u, 0x00000000u, 0xbf800000u
        },
        {},
        {
            0xbf800000u, 0xbf800000u, 0xbf800000u, 0x00000000u, 0x40000000u,
            0x3f800000u, 0x3f800000u, 0x00000000u, 0xbdcccccdu
        },
        {},
        {
            0xc0000000u, 0x00000000u, 0xbf800000u, 0x00000000u, 0x40000000u,
            0x00000000u, 0x3f800000u, 0x00000000u, 0x3ecccccdu, 0x3ecccccdu,
            0x3ecccccdu, 0x00000000u, 0x3f400000u, 0x3e99999au, 0x3f000000u,
            0x3ecccccdu, 0x3b449ba6u, 0x3b449ba6u
        },
        {},
        {
            0xbf800000u, 0xbf800000u, 0x3f800000u, 0x00000000u, 0x3f800000u,
            0x3f800000u, 0x3f800000u, 0x00000000u, 0xbf000000u
        },
        {},
        {
            0xbf800000u, 0xbf800000u, 0xbf800000u, 0x00000000u, 0x40000000u,
            0x3f800000u, 0x3f800000u, 0x00000000u, 0xbd4ccccdu
        },
        {},
        {
            0xbf000000u, 0x00000000u, 0xbf800000u, 0x00000000u, 0x3f000000u,
            0x00000000u, 0x3f800000u, 0x00000000u, 0x3e4ccccdu, 0x3e4ccccdu,
            0x3e4ccccdu, 0x00000000u, 0x3fc00000u, 0x3f000000u, 0x3f800000u,
            0x3f800000u, 0x3bc49ba6u, 0x3bc49ba6u
        },
        {},
        {
            0xbf800000u, 0xbf800000u, 0x3f800000u, 0x00000000u, 0x3f800000u,
            0x3f800000u, 0x3f800000u, 0x00000000u, 0xbe800000u
        },
        {},
        {
            0xc0200000u, 0xbf800000u, 0xbf800000u, 0x00000000u, 0x40000000u,
            0x3f800000u, 0x3f800000u, 0x00000000u, 0xbdcccccdu
        },
        {},
        {
            0xc0000000u, 0x00000000u, 0xbf800000u, 0x00000000u, 0x40000000u,
            0x00000000u, 0x3f800000u, 0x00000000u, 0x3f000000u, 0x3f000000u,
            0x3f000000u, 0x00000000u, 0x3f000000u, 0x3e4ccccdu, 0x3f000000u,
            0x3f000000u, 0x3b03126fu, 0x3b03126fu
        },
        {},
        {
            0xbf800000u, 0xbf800000u, 0x3f800000u, 0x00000000u, 0x3f800000u,
            0x3f800000u, 0x3f800000u, 0x00000000u, 0xbd4ccccdu
        },
        {},
        {
            0xbf000000u, 0xbf800000u, 0xbf800000u, 0x00000000u, 0x3f000000u,
            0x3f800000u, 0x3f800000u, 0x00000000u, 0xbca3d70au
        },
        {},
        {
            0xbf000000u, 0x00000000u, 0xbf800000u, 0x00000000u, 0x3f000000u,
            0x00000000u, 0x3f800000u, 0x00000000u, 0x3dcccccdu, 0x3dcccccdu,
            0x3dcccccdu, 0x00000000u, 0x3fc00000u, 0x3f000000u, 0x3f800000u,
            0x3f800000u, 0x3bc49ba6u, 0x3bc49ba6u
        },
        {},
        {
            0xbf800000u, 0xbf800000u, 0x3f800000u, 0x00000000u, 0x3f800000u,
            0x3f800000u, 0x3f800000u, 0x00000000u, 0xbe800000u
        },
        {},
        {
            0xc0200000u, 0xbf800000u, 0xbf800000u, 0x00000000u, 0x40000000u,
            0x3f800000u, 0x3f800000u, 0x00000000u, 0xbdcccccdu
        },
        {},
        {
            0xc0000000u, 0x00000000u, 0xbf800000u, 0x00000000u, 0x40000000u,
            0x00000000u, 0x3f800000u, 0x00000000u, 0x3f000000u, 0x3f000000u,
            0x3f000000u, 0x00000000u, 0x3f000000u, 0x3e4ccccdu, 0x3f000000u,
            0x3f000000u, 0x3b03126fu, 0x3b03126fu
        },
        {},
        {
            0xbf800000u, 0xbf800000u, 0x3f800000u, 0x00000000u, 0x3f800000u,
            0x3f800000u, 0x3f800000u, 0x00000000u, 0xbd4ccccdu
        },
        {},
        {
            0xbf000000u, 0xbf800000u, 0xbf800000u, 0x00000000u, 0x3f000000u,
            0x3f800000u, 0x3f800000u, 0x00000000u, 0xbca3d70au
        },
        {},
        {
            0xbf000000u, 0x00000000u, 0xbf800000u, 0x00000000u, 0x3f000000u,
            0x00000000u, 0x3f800000u, 0x00000000u, 0x3dcccccdu, 0x3dcccccdu,
            0x3dcccccdu, 0x00000000u, 0x3fc00000u, 0x3f000000u, 0x3f800000u,
            0x3f800000u, 0x3bc49ba6u, 0x3bc49ba6u
        },
        {},
        {
            0xbf800000u, 0xbf800000u, 0x3f800000u, 0x00000000u, 0x3f800000u,
            0x3f800000u, 0x3f800000u, 0x00000000u, 0xbe800000u
        },
        {},
        {
            0xc0200000u, 0xbf800000u, 0xbf800000u, 0x00000000u, 0x40000000u,
            0x3f800000u, 0x3f800000u, 0x00000000u, 0xbdcccccdu
        },
        {},
        {
            0xc0000000u, 0x00000000u, 0xbf800000u, 0x00000000u, 0x40000000u,
            0x00000000u, 0x3f800000u, 0x00000000u, 0x3f000000u, 0x3f000000u,
            0x3f000000u, 0x00000000u, 0x3f000000u, 0x3e4ccccdu, 0x3f000000u,
            0x3f000000u, 0x3b03126fu, 0x3b03126fu
        },
        {},
        {
            0xbf800000u, 0xbf800000u, 0x3f800000u, 0x00000000u, 0x3f800000u,
            0x3f800000u, 0x3f800000u, 0x00000000u, 0xbd4ccccdu
        },
        {},
        {
            0xbf000000u, 0xbf800000u, 0xbf800000u, 0x00000000u, 0x3f000000u,
            0x3f800000u, 0x3f800000u, 0x00000000u, 0xbca3d70au
        },
        {},
        {
            0xbf000000u, 0x00000000u, 0xbf800000u, 0x00000000u, 0x3f000000u,
            0x00000000u, 0x3f800000u, 0x00000000u, 0x3dcccccdu, 0x3dcccccdu,
            0x3dcccccdu, 0x00000000u
        }
    }
};
NFS_COPY_ALIAS(data_008ED5C0, group_008ED5C0, 0);
NFS_COPY_ALIAS(data_008ED5CB, group_008ED5C0, 11);

NFS_COPY_DATA(0x008EDE00)
Data_008EDE00 NFS_COPY_NAME(data_008EDE00) = {
    1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f
};

NFS_COPY_DATA(0x008EDE1C)
Data_008EDE1C NFS_COPY_NAME(data_008EDE1C) = {
    0x3f800000u, 0x3f800000u, 0x3f800000u, 0x3f800000u, 0x3f800000u,
    0x3f800000u, 0x3f800000u
};

NFS_COPY_DATA(0x008EDE38)
Data_008EDE38 NFS_COPY_NAME(data_008EDE38) = {
    0x3f800000u, 0x3f800000u, 0x3f800000u, 0x3f800000u, 0x3f800000u,
    0x3f800000u, 0x3f800000u, 0xbf800000u, 0xbdcccccdu, 0x00000000u,
    0x3dcccccdu, 0x3f800000u, 0x00000000u, 0x3e4ccccdu, 0x3e051eb8u,
    0xbda3d70au, 0xbe4ccccdu, 0xbe051eb8u, 0xbd8f5c29u, 0xbcf5c28fu,
    0x00000000u, 0x00000000u, 0x3ca3d70au, 0x3e800000u, 0x3f7d70a4u, 0x00000000u
};

NFS_COPY_DATA(0x008EDEA0)
uint32_t NFS_COPY_NAME(data_008EDEA0) = 0x00000002u;

NFS_COPY_DATA(0x008EDEA4)
float NFS_COPY_NAME(data_008EDEA4) = 3.06f;

NFS_COPY_DATA(0x008EDEA8)
Data_008EDEA8 NFS_COPY_NAME(data_008EDEA8) = {
    7.16f, 0x3d4ccccdu,
    {{0.0f, 0.0f}, {0.3f, 0.03f}, {0.6f, 0.15f}, {0.9f, 0.4f}, {1.0f, 1.0f}}
};

NFS_COPY_DATA(0x008EDED8)
uint32_t NFS_COPY_NAME(data_008EDED8) = 0x3f400000u;

NFS_COPY_DATA(0x008EDEDC)
uint32_t NFS_COPY_NAME(data_008EDEDC) = 0x43400000u;

NFS_COPY_DATA(0x008EDF1C)
Data_008EDF1C NFS_COPY_NAME(data_008EDF1C) = {
    0x2aaa, {0x00, 0x00}, 0x3c000000u, {}
};

NFS_COPY_DATA(0x008EE000)
Data_008EE000 NFS_COPY_NAME(data_008EE000) = {
    {0x40c90fdbu, 0x3fc90fdbu, 0x54442d18u, 0x401921fbu, 0x54442d18u, 0x3ff921fbu}
};

NFS_COPY_DATA(0x008EE02C)
Data_008EE02C NFS_COPY_NAME(data_008EE02C) = {
    {
        0x1.0000000000000p+3f, 0x0.0p+0f, 0x1.a000000000000p+3f, 0x1.0000000000000p+0f
    },
    {0x00000000u, 0x00000002u, 0x00000000u, 0x3f800000u, 0x3f800000u},
    defaultCubicCameraPoses_ref,
    {0x00000002u, 0x00000000u, 0x3f800000u, 0x3f800000u}, data_008ED5C0_ref,
    {0x00000002u, 0x00000000u, 0x3f800000u, 0x3f800000u},
    data_008ED5CB_ref + 0x155,
    {0x00000002u, 0x00000000u, 0x3f800000u, 0x3f800000u},
    data_008ED5CB_ref + 0x2b5,
    {0x00000002u, 0x00000000u, 0x3f800000u, 0x3f800000u},
    data_008ED5CB_ref + 0x415,
    {0x00000002u, 0x00000000u, 0x3f800000u, 0x3f800000u},
    data_008ED5CB_ref + 0x575,
    {0x00000002u, 0x00000000u, 0x3f800000u, 0x3f800000u},
    data_008ED5CB_ref + 0x6d5,
    {
        0x3f800000u, 0x3f800000u, 0x3f800000u, 0x3f800000u, 0x3f828f5cu,
        0x3f800000u, 0x3f900000u, 0x3f800000u, 0x3f99999au, 0x3f800000u
    },
    {},
    {
        0xc189999au, 0x00000000u, 0x40c00000u, 0x00000000u, 0xc17ccccdu,
        0x00000000u, 0x408ccccdu, 0x00000000u
    }
};

NFS_COPY_DATA(0x008EE120)
uint32_t NFS_COPY_NAME(data_008EE120) = 0xc1200000u;

NFS_COPY_DATA(0x008EE124)
uint32_t NFS_COPY_NAME(data_008EE124) = 0x00000000u;

NFS_COPY_DATA(0x008EE128)
Data_008EE128 NFS_COPY_NAME(data_008EE128) = {
    0x40a00000u,
    {
        0x00000000u, 0xc0a00000u, 0x00000000u, 0x3fc00000u, 0x00000000u,
        0x3f47c505u, 0xc045eb5bu, 0x3f655cfbu, 0x00000000u
    }
};

NFS_COPY_DATA(0x008EE168)
Data_008EE168 NFS_COPY_NAME(data_008EE168) = {
    "Z*O>", {}, {0x3eddf7a5u, 0x3fe1aa50u}, {}, 0x3f800000u,
    {
        0x00000000u, 0x40000000u, 0x00000000u, 0x3fc00000u, 0x463b8000u,
        0x3f000000u, 0x00000000u, 0x3f99999au, 0x45bb8000u, 0x3f000000u,
        0x00000000u
    }
};

NFS_COPY_DATA(0x008EE1B0)
Data_008EE1B0 NFS_COPY_NAME(data_008EE1B0) = {
    0x00000002u, 0.0f, 0x3f800000u, 1.0f, data_008EE168_ref + 0x28, {},
    {
        0xc0000000u, 0xc0400000u, 0x3f99999au, 0x00000000u, 0xc0000000u,
        0xc0200000u, 0x3fa66666u, 0x00000000u, 0xc0000000u, 0x00000000u,
        0x3fc00000u, 0x00000000u, 0xc0000000u, 0x40200000u, 0x3fa66666u,
        0x00000000u, 0xc0000000u, 0x40400000u, 0x3f99999au, 0x00000000u,
        0x40000000u, 0x463b8000u, 0x40c00000u, 0x45bb8000u
    }
};

NFS_COPY_DATA(0x008EE230)
Data_008EE230 NFS_COPY_NAME(data_008EE230) = {
    0x00000005u, 0.0f, 0x3f800000u, 4.0f, data_008EE1B0_ref + 0x20
};

NFS_COPY_DATA(0x008EE244)
Data_008EE244 NFS_COPY_NAME(data_008EE244) = {
    0x00000002u, 0.0f, 0x3f800000u, 1.0f, data_008EE1B0_ref + 0x70, {}
};

NFS_COPY_DATA(0x008EE260)
float NFS_COPY_NAME(data_008EE260) = 20.0f;

NFS_COPY_DATA(0x008EE264)
float NFS_COPY_NAME(data_008EE264) = 20.0f;

NFS_COPY_DATA(0x008EE268)
Data_008EE268 NFS_COPY_NAME(data_008EE268) = {
    100.0f, {}, 0x3f800000u, {}, 0x447a0000u, {}
};

NFS_COPY_DATA(0x008EE2B0)
float NFS_COPY_NAME(data_008EE2B0) = 0.0f;

NFS_COPY_DATA(0x008EE2B4)
float NFS_COPY_NAME(data_008EE2B4) = 0.5f;

NFS_COPY_DATA(0x008EE2B8)
Data_008EE2B8 NFS_COPY_NAME(data_008EE2B8) = {0.0f, {}};

NFS_COPY_DATA(0x008EE2C0)
uint32_t NFS_COPY_NAME(data_008EE2C0) = 0x40000000u;

NFS_COPY_DATA(0x008EE2C4)
uint32_t NFS_COPY_NAME(data_008EE2C4) = 0x00000000u;

NFS_COPY_DATA(0x008EE2C8)
Data_008EE2C8 NFS_COPY_NAME(data_008EE2C8) = {
    0x00000000u, {}, 0xc2a00000u, {}, {0x3f800000u, 0x00000000u}, -1.0f, -1.0f,
    -0.2f, 0x00000000u, 0x3f800000u, 0x3f800000u, 0x3f800000u, 0x00000000u
};

NFS_COPY_DATA(0x008EE310)
float NFS_COPY_NAME(data_008EE310) = 0.05f;

NFS_COPY_DATA(0x008EE314)
float NFS_COPY_NAME(data_008EE314) = 0.05f;

NFS_COPY_DATA(0x008EE318)
Data_008EE318 NFS_COPY_NAME(data_008EE318) = {0.02f, {}};

NFS_COPY_DATA(0x008EE4B4)
Data_008EE4B4 NFS_COPY_NAME(data_008EE4B4) = {
    0xffffffffu, {0x00800000u, 0x7e800000u}
};

NFS_COPY_DATA(0x008F8370)
float NFS_COPY_NAME(data_008F8370) = -1200.0f;

NFS_COPY_DATA(0x008F8374)
float NFS_COPY_NAME(data_008F8374) = 2000.0f;

NFS_COPY_DATA(0x008F8378)
Data_008F8378 NFS_COPY_NAME(data_008F8378) = {0.0f, {}};

NFS_COPY_DATA(0x008F86F4)
uint32_t NFS_COPY_NAME(data_008F86F4) = 0x3f000000u;

NFS_COPY_DATA(0x008EE320)
constinit ICEManagerStorage NFS_COPY_NAME(iceManagerStorage) = {
    nullptr, nullptr, nullptr, nullptr, nullptr, 0, 0, 0, 0, nullptr, 0, {},
    0x00000003u, {}, 0.0f, 0.0f, 0.0f, {}, 0x00000000u, {{}}, 0, 0x00,
    {}, 0x00000000u, 0x00, {}
};
NFS_COPY_ALIAS(data_008EE320, iceManagerStorage, 0);

}  // namespace nfs::copy
