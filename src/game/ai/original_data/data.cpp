// .data: ai.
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
#include "game/ai/navigation/current_gps.h"
#include "game/ai/original_data/objects.h"
#include "game/ai/navigation/spawn_candidate_order.h"
#include "game/ai/pursuit/pursuit_disable_gate.h"

namespace nfs::ai {
NFS_COPY_DATA(0x0090D5E8)
constinit SpawnCandidateOrdering NFS_COPY_NAME(spawnCandidateOrdering) = {};
NFS_COPY_ALIAS(data_0090D5E8, spawnCandidateOrdering, 0);

NFS_COPY_DATA(0x0090D5EC)
constinit PursuitDisableGate NFS_COPY_NAME(pursuitDisableGate) = {};
NFS_COPY_ALIAS(data_0090D5EC, pursuitDisableGate, 0);
}

namespace nfs::copy {

NFS_COPY_REF(data_008EB200);
NFS_COPY_REF(data_008EB22C);
NFS_COPY_REF(data_008EB23F);
NFS_COPY_REF(data_008EB290);
NFS_COPY_REF(rdata_008906CC);
NFS_COPY_REF(rdata_00890730);

NFS_COPY_DATA(0x008EB1F8)
float NFS_COPY_NAME(data_008EB1F8) = 25.0f;

NFS_COPY_DATA(0x008EB1FC)
float NFS_COPY_NAME(data_008EB1FC) = 50.0f;

NFS_COPY_DATA(0x008EB28C)
uint32_t NFS_COPY_NAME(data_008EB28C) = 0x00000004u;

NFS_COPY_DATA(0x008EB290)
Data_008EB290 NFS_COPY_NAME(data_008EB290) = {
    0x00000004u,
    {
        0x3ea7ef9eu, 0x3e6147aeu, 0x3e178d50u, 0x3deb851fu, 0x3db851ecu,
        0x3d978d50u, 0x3d6978d5u, 0x3d48b439u, 0x3d3020c5u, 0x3d23d70au,
        0x00000000u, 0x3d9b4c3cu, 0x3d9b4c3cu, 0x3d973216u, 0x3d776923u,
        0x3d406e1au, 0x3d406e1au, 0x3d24f00fu, 0x3d24f00fu, 0x3d24f00fu,
        0x3e570a3du, 0x3e79db23u, 0x3e88b439u, 0x3e947ae1u, 0x3e9c28f6u,
        0x3ea45a1du, 0x3ea7ef9eu, 0x3eac0831u, 0x3eae978du, 0x3eb020c5u
    }
};

NFS_COPY_DATA(0x008EB30C)
Data_008EB30C NFS_COPY_NAME(data_008EB30C) = {
    75.0f, {0x40000000u, 0x40c00000u}
};

NFS_COPY_DATA(0x008EB318)
Data_008EB318 NFS_COPY_NAME(data_008EB318) = {
    3.0f,
    {
        0x00000001u, 0x42f00000u, 0x00800000u, 0x7e800000u, 0x3d7a00fau,
        0x418311ecu, 0x3df0f0f1u, 0x41080000u
    }
};

NFS_COPY_DATA(0x008EB3A8)
Data_008EB3A8 NFS_COPY_NAME(data_008EB3A8) = {
    0x00000002u, 0.0f, 0x3f800000u, 1.0f, data_008EB200_ref + 0x4
};

NFS_COPY_DATA(0x008EB40C)
Data_008EB40C NFS_COPY_NAME(data_008EB40C) = {
    0x00000004u, 0.0f, 0x3f800000u, 3.0f, data_008EB22C_ref
};

NFS_COPY_DATA(0x008EB420)
Data_008EB420 NFS_COPY_NAME(data_008EB420) = {
    0x00000002u, 0.0f, 0x3f800000u, 1.0f, data_008EB22C_ref + 0x10
};

NFS_COPY_DATA(0x008EB434)
Data_008EB434 NFS_COPY_NAME(data_008EB434) = {
    0x00000002u, 0.0f, 0x42c80000u, 0.01f, data_008EB23F_ref + 0x5, 0x00000002u,
    0.0f, 0x42c80000u, 0.01f, data_008EB23F_ref + 0xd,
    {0x00000005u, 0x00000000u, 0x42c80000u, 0x3d23d70au},
    data_008EB23F_ref + 0x15,
    {0x00000005u, 0x00000000u, 0x42c80000u, 0x3d23d70au},
    data_008EB23F_ref + 0x15,
    {0x00000002u, 0x00000000u, 0x42c80000u, 0x3c23d70au},
    data_008EB23F_ref + 0x3d,
    {0x00000002u, 0x00000000u, 0x42c80000u, 0x3c23d70au},
    data_008EB23F_ref + 0x45, 0x00000003u,
    {0x00000000u, 0x3f800000u, 0x40000000u}, rdata_008906CC_ref + 0x40
};

NFS_COPY_DATA(0x008EB4C0)
Data_008EB4C0 NFS_COPY_NAME(data_008EB4C0) = {
    0x00000003u, 0.0f, 0x3f800000u, 2.0f, rdata_008906CC_ref + 0x4c
};

NFS_COPY_DATA(0x008EB4D4)
Data_008EB4D4 NFS_COPY_NAME(data_008EB4D4) = {
    0x00000003u, 0.0f, 0x3f800000u, 2.0f, rdata_00890730_ref + 0x18
};

NFS_COPY_DATA(0x008EB4E8)
Data_008EB4E8 NFS_COPY_NAME(data_008EB4E8) = {
    0x00000003u, 0.0f, 0x3f800000u, 2.0f, rdata_00890730_ref + 0x24
};

NFS_COPY_DATA(0x008EB4FC)
Data_008EB4FC NFS_COPY_NAME(data_008EB4FC) = {
    0x00000003u, 0.0f, 0x3f800000u, 2.0f, rdata_00890730_ref + 0x34
};

NFS_COPY_DATA(0x008EB5A8)
Data_008EB5A8 NFS_COPY_NAME(data_008EB5A8) = {
    0x0000000au, 0.0f, 0x43200000u, 0.05625f, data_008EB290_ref + 0x4
};

NFS_COPY_DATA(0x008EB5BC)
Data_008EB5BC NFS_COPY_NAME(data_008EB5BC) = {
    0x0000000au, 0.0f, 0x43200000u, 0.05625f, data_008EB290_ref + 0x2c
};

NFS_COPY_DATA(0x008EB5D0)
Data_008EB5D0 NFS_COPY_NAME(data_008EB5D0) = {
    0x0000000au, 0.0f, 0x43200000u, 0.05625f, data_008EB290_ref + 0x54, 0x00000000u
};

NFS_COPY_DATA(0x008EC0F0)
Data_008EC0F0 NFS_COPY_NAME(data_008EC0F0) = {
    0x9537acb7u, 0x5d6e3e54u, 0x5d6e3e54u, 0xe6d4bee9u, 0xa3a1d182u,
    0x3e8ea090u, 0x43ce4bc3u, 0xd601789eu, 0x5d6e3e54u, 0x5d6e3e54u,
    0x531a3488u, 0xebaf2926u, 0xe6d4bee9u, 0x43ce4bc3u, 0x3e8ea090u,
    0xd601789eu, 0x5d6e3e54u, 0x5d6e3e54u, 0x5d6e3e54u, 0x38b38226u,
    0x5d6e3e54u, 0x38b38226u, 0x9537acb7u, 0x0a92cc67u, 0xa2d70bbdu,
    0x5f3b560du, 0x531a3488u, 0x531a3488u, 0xebaf2926u, 0xe6d4bee9u,
    0xa9b509c4u, 0xebaf2926u, 0xa2d70bbdu, 0xa2d70bbdu, 0x0a92cc67u,
    0x531a3488u, 0x5ec98756u, 0xe6d4bee9u, 0x9537acb7u, 0x43ce4bc3u,
    0xa4eb6688u, 0xa4eb6688u, 0xa4eb6688u, 0xa4eb6688u, 0xa4eb6688u,
    0xa4eb6688u, 0xa4eb6688u, 0xd37c806du, 0x5d6e3e54u, 0x5d6e3e54u,
    0x5d6e3e54u, 0x43ce4bc3u, 0x531a3488u, 0x5ec98756u, 0xe6d4bee9u,
    0xebaf2926u, 0x6f67f7f5u, 0x43ce4bc3u, 0xebaf2926u, 0xe6d4bee9u,
    0x531a3488u, 0x5ec98756u, 0x43ce4bc3u, 0xebaf2926u, 0x5d6e3e54u,
    0x5d6e3e54u, 0x5d6e3e54u, 0xe6d4bee9u, 0x531a3488u, 0x5ec98756u,
    0x43ce4bc3u, 0xebaf2926u
};

NFS_COPY_DATA(0x0090D5F4)
Group_0090D5F4 NFS_COPY_NAME(group_0090D5F4) = {{0x00000000u, {}}, {0x00, {}}};
NFS_COPY_ALIAS(data_0090D5F4, group_0090D5F4, 0);
NFS_COPY_ALIAS(data_0090D5FA, group_0090D5F4, 6);

NFS_COPY_DATA(0x0090D5FC)
float NFS_COPY_NAME(data_0090D5FC) = 0.0f;

NFS_COPY_DATA(0x0090D600)
Data_0090D600 NFS_COPY_NAME(data_0090D600) = {0.0f, {}};

NFS_COPY_DATA(0x0090D608)
Data_0090D608 NFS_COPY_NAME(data_0090D608) = {0x00, {}};

NFS_COPY_DATA(0x0090D60C)
uint32_t NFS_COPY_NAME(data_0090D60C) = 0x00000000u;

NFS_COPY_DATA(0x0090D610)
Group_0090D610 NFS_COPY_NAME(group_0090D610) = {0x00, {0x00, {}}};
NFS_COPY_ALIAS(data_0090D610, group_0090D610, 0);
NFS_COPY_ALIAS(data_0090D611, group_0090D610, 1);

NFS_COPY_DATA(0x0090D614)
float NFS_COPY_NAME(data_0090D614) = 0.0f;

NFS_COPY_DATA(0x0090D618)
float NFS_COPY_NAME(data_0090D618) = 0.0f;

NFS_COPY_DATA(0x0090D61C)
Group_0090D61C NFS_COPY_NAME(group_0090D61C) = {{0x00000000u, {}}, {0x00, {}}};
NFS_COPY_ALIAS(data_0090D61C, group_0090D61C, 0);
NFS_COPY_ALIAS(data_0090D621, group_0090D61C, 5);

NFS_COPY_DATA(0x0090D660)
Data_0090D660 NFS_COPY_NAME(data_0090D660) = {
    nullptr, nullptr, 0x00000000u, 0x00000000u, {}
};

NFS_COPY_DATA(0x0090D6F0)
uint32_t NFS_COPY_NAME(data_0090D6F0) = 0x00000000u;

NFS_COPY_DATA(0x0090D73C)
Data_0090D73C NFS_COPY_NAME(data_0090D73C) = {
    0x00000000u, nullptr, 0x00000000u
};

NFS_COPY_DATA(0x0090D8EC)
NfsPtr NFS_COPY_NAME(data_0090D8EC) = nullptr;

NFS_COPY_DATA(0x0090D970)
float NFS_COPY_NAME(data_0090D970) = 0.0f;

NFS_COPY_DATA(0x0090D974)
uint32_t NFS_COPY_NAME(data_0090D974) = 0x00000000u;

NFS_COPY_DATA(0x0090D978)
uint32_t NFS_COPY_NAME(data_0090D978) = 0x00000000u;

NFS_COPY_DATA(0x0090D97C)
uint32_t NFS_COPY_NAME(data_0090D97C) = 0x00000000u;

NFS_COPY_DATA(0x0090D980)
uint32_t NFS_COPY_NAME(data_0090D980) = 0x00000000u;

NFS_COPY_DATA(0x0090D984)
uint32_t NFS_COPY_NAME(data_0090D984) = 0x00000000u;

NFS_COPY_DATA(0x0090D988)
uint32_t NFS_COPY_NAME(data_0090D988) = 0x00000000u;

NFS_COPY_DATA(0x0090D98C)
uint32_t NFS_COPY_NAME(data_0090D98C) = 0x00000000u;

NFS_COPY_DATA(0x0090D990)
uint32_t NFS_COPY_NAME(data_0090D990) = 0x00000000u;

NFS_COPY_DATA(0x0090D9A0)
uint32_t NFS_COPY_NAME(data_0090D9A0) = 0x00000000u;

NFS_COPY_DATA(0x0090D9A4)
uint32_t NFS_COPY_NAME(data_0090D9A4) = 0x00000000u;

NFS_COPY_DATA(0x0090D9A8)
Data_0090D9A8 NFS_COPY_NAME(data_0090D9A8) = {0.0f, {}};

}  // namespace nfs::copy

namespace nfs::ai {

NFS_COPY_DATA(0x0090D8E4)
constinit Gps* NFS_COPY_NAME(currentGps) = nullptr;
NFS_COPY_ALIAS(data_0090D8E4, currentGps, 0);

}  // namespace nfs::ai
