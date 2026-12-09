// .rdata: race.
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
#include "game/race/original_data/objects.h"

namespace nfs::copy {

NFS_COPY_CODE(8147456);

NFS_COPY_CODE(6193632);
NFS_COPY_CODE(6195136);
NFS_COPY_CODE(6172000);
NFS_COPY_CODE(6271312);
NFS_COPY_CODE(6271552);
NFS_COPY_CODE(6199680);
NFS_COPY_CODE(6280832);
NFS_COPY_CODE(6280944);
NFS_COPY_CODE(6199776);
NFS_COPY_CODE(6175856);
NFS_COPY_CODE(6175792);
NFS_COPY_CODE(6175808);
NFS_COPY_CODE(6175824);
NFS_COPY_CODE(6175872);
NFS_COPY_CODE(6254128);
NFS_COPY_CODE(6175840);
NFS_COPY_CODE(6200432);
NFS_COPY_CODE(6175776);
NFS_COPY_CODE(6200512);
NFS_COPY_CODE(6176000);
NFS_COPY_CODE(6200592);
NFS_COPY_CODE(6176096);

NFS_COPY_RDATA(0x008A39A8)
const GameplayObjectInterfaceTables NFS_COPY_NAME(gameplayObjectInterfaceTables) = {
    {
        &nfs_code_6193632, &nfs_code_8147456
    },
    {
        &nfs_code_6195136, &nfs_code_6172000
    },
    {
        &nfs_code_6271312, &nfs_code_6271552, &nfs_code_6199680
    },
    {
        &nfs_code_6280832, &nfs_code_6280944, &nfs_code_6199776
    },
    {
        &nfs_code_6175856, &nfs_code_6175792, &nfs_code_6175808, &nfs_code_6175824,
        &nfs_code_6175872, &nfs_code_6254128, &nfs_code_6175840
    },
    {
        &nfs_code_6200432, &nfs_code_6175776
    },
    {
        &nfs_code_6200512, &nfs_code_6176000
    },
    {
        &nfs_code_6200592, &nfs_code_6176096
    }
};
NFS_COPY_ALIAS(rdata_008A39A8, gameplayObjectInterfaceTables, 0);

// Physical remnants belong to the removed run, not to the live EH object.
template <typename T, unsigned N>
struct __attribute__((packed)) RdataWithRemovedTail {
    T payload;
    uint8_t removed_tail[N];
};

NFS_COPY_CODE(6130800);
NFS_COPY_CODE(6130880);
NFS_COPY_CODE(6130912);
NFS_COPY_CODE(6131760);
NFS_COPY_CODE(6143664);
NFS_COPY_CODE(6152368);
NFS_COPY_CODE(6195744);
NFS_COPY_CODE(6220368);
NFS_COPY_CODE(6222896);

NFS_COPY_RDATA(0x0089536C)
const Rdata_0089536C NFS_COPY_NAME(rdata_0089536C) = {"PowerSlide", {}};

NFS_COPY_RDATA(0x00895378)
const Rdata_00895378 NFS_COPY_NAME(rdata_00895378) = "ReplaySlide";

NFS_COPY_RDATA(0x00895384)
const Rdata_00895384 NFS_COPY_NAME(rdata_00895384) = "Burnout";

NFS_COPY_RDATA(0x0089538C)
const Rdata_0089538C NFS_COPY_NAME(rdata_0089538C) = {"ReplayBurnout", {}};

NFS_COPY_RDATA(0x0089539C)
const Rdata_0089539C NFS_COPY_NAME(rdata_0089539C) = {"Corner", {}};

NFS_COPY_RDATA(0x008953A4)
const Rdata_008953A4 NFS_COPY_NAME(rdata_008953A4) = {"ReplayCorner", {}};

NFS_COPY_RDATA(0x008953B4)
const Rdata_008953B4 NFS_COPY_NAME(rdata_008953B4) = {"Speed", {}};

NFS_COPY_RDATA(0x008953BC)
const Rdata_008953BC NFS_COPY_NAME(rdata_008953BC) = {"Jump", {}};

NFS_COPY_RDATA(0x008953C8)
const Rdata_008953C8 NFS_COPY_NAME(rdata_008953C8) = {
    "ReplaySpeed",
    {
        0x40490fdbu, 0x40c90fdbu, 0x3e22f983u, 0x358637bdu, 0x40490fdbu,
        0x40490fdbu
    }
};

NFS_COPY_RDATA(0x008A3628)
const Rdata_008A3628 NFS_COPY_NAME(rdata_008A3628) = {0.1f, "Final", {}};

NFS_COPY_RDATA(0x008A3634)
const Rdata_008A3634 NFS_COPY_NAME(rdata_008A3634) = {"RampDown", {}};

NFS_COPY_RDATA(0x008A3640)
const Rdata_008A3640 NFS_COPY_NAME(rdata_008A3640) = {"Peak", {}};

NFS_COPY_RDATA(0x008A3648)
const Rdata_008A3648 NFS_COPY_NAME(rdata_008A3648) = {"RampUp", {}};

NFS_COPY_RDATA(0x008A3650)
const Rdata_008A3650 NFS_COPY_NAME(rdata_008A3650) = "Initial";

NFS_COPY_RDATA(0x008A36E0)
const Rdata_008A36E0 NFS_COPY_NAME(rdata_008A36E0) = {
    {&nfs_code_6130800, &nfs_code_6130880, &nfs_code_6130912, &nfs_code_6131760},
    {0x40490fdbu, 0x40c90fdbu, 0x3e22f983u, 0x358637bdu, 0x40490fdbu}
};

NFS_COPY_RDATA(0x008A38EC)
const Rdata_008A38EC NFS_COPY_NAME(rdata_008A38EC) = {"Checkpoint %d", {}};

NFS_COPY_RDATA(0x008A38FC)
const Rdata_008A38FC NFS_COPY_NAME(rdata_008A38FC) = "Finish Line";

NFS_COPY_RDATA(0x008A3908)
const Rdata_008A3908 NFS_COPY_NAME(rdata_008A3908) = {"Start Line", {}};

NFS_COPY_RDATA(0x008A3914)
const Rdata_008A3914 NFS_COPY_NAME(rdata_008A3914) = {"RACERNAME_%03d", {}};

NFS_COPY_RDATA(0x008A3924)
const Rdata_008A3924 NFS_COPY_NAME(rdata_008A3924) = {"RACERNAME_000", {}};

NFS_COPY_RDATA(0x008A3934)
const Rdata_008A3934 NFS_COPY_NAME(rdata_008A3934) = "Handler";

NFS_COPY_RDATA(0x008A397C)
const Rdata_008A397C NFS_COPY_NAME(rdata_008A397C) = {
    &nfs_code_8147456, &nfs_code_8147456, &nfs_code_6152368, &nfs_code_8147456,
    &nfs_code_8147456
};

NFS_COPY_RDATA(0x008A3A60)
const Rdata_008A3A60 NFS_COPY_NAME(rdata_008A3A60) = {
    &nfs_code_6222896, &nfs_code_6220368, &nfs_code_6195744, &nfs_code_6143664
};

NFS_COPY_RDATA(0x008A3AF8)
const Rdata_008A3AF8 NFS_COPY_NAME(rdata_008A3AF8) = "initial";

NFS_COPY_RDATA(0x008A3B00)
const Rdata_008A3B00 NFS_COPY_NAME(rdata_008A3B00) = "ChangeState";

NFS_COPY_RDATA(0x008A3BD0)
const Rdata_008A3BD0 NFS_COPY_NAME(rdata_008A3BD0) = {
    "BLACKLIST_RIVAL_%02d_LEADERBOARD", {}
};

NFS_COPY_RDATA(0x008B0D3C)
const Rdata_008B0D3C NFS_COPY_NAME(rdata_008B0D3C) = {"4.1.4", 0x00, 0x00};

NFS_COPY_RDATA(0x008B4748)
const float NFS_COPY_NAME(rdata_008B4748) = 0.07692308f;

NFS_COPY_RDATA(0x008B4864)
const Rdata_008B4864 NFS_COPY_NAME(rdata_008B4864) = {"Error!", {}};

NFS_COPY_RDATA(0x008B486C)
const Rdata_008B486C NFS_COPY_NAME(rdata_008B486C) = "Invalid";

NFS_COPY_RDATA(0x008B4874)
const Rdata_008B4874 NFS_COPY_NAME(rdata_008B4874) = {"NISCar", {}};

NFS_COPY_RDATA(0x008B487C)
const Rdata_008B487C NFS_COPY_NAME(rdata_008B487C) = {"AIHeli", {}};

NFS_COPY_RDATA(0x008B4884)
const Rdata_008B4884 NFS_COPY_NAME(rdata_008B4884) = {"AITraffic", {}};

NFS_COPY_RDATA(0x008B4890)
const Rdata_008B4890 NFS_COPY_NAME(rdata_008B4890) = {"AICop", {}};

NFS_COPY_RDATA(0x008B4898)
const Rdata_008B4898 NFS_COPY_NAME(rdata_008B4898) = "AIRacer";

NFS_COPY_RDATA(0x008B48A0)
const Rdata_008B48A0 NFS_COPY_NAME(rdata_008B48A0) = {"RemotePlayer", {}};

NFS_COPY_RDATA(0x008D7438)
const Group_008D7438 NFS_COPY_NAME(group_008D7438) = {{}};


NFS_COPY_REF(rdata_008D6FCC);
// Restore 12 physical bytes after the removed run at 0x008D6FF0 (108 original bytes).
using Group_008D6FCCWithTail = RdataWithRemovedTail<Rdata_008D6FCC, 12>;
static_assert(sizeof(Group_008D6FCCWithTail) == sizeof(Rdata_008D6FCC) + 12);
static_assert(offsetof(Group_008D6FCCWithTail, payload) == 0);

NFS_COPY_RDATA(0x008D6FCC)
const Group_008D6FCCWithTail NFS_COPY_NAME(group_008D6FCC_with_tail) = {{
    -1, nullptr, 0x19930520u, 1, rdata_008D6FCC_ref,
    0, nullptr, 0, nullptr
}, {}};
NFS_COPY_ALIAS(rdata_008D6FCC, group_008D6FCC_with_tail, 0);
NFS_COPY_ALIAS(rdata_008D6FD4, rdata_008D6FCC, 8);
NFS_COPY_CODE(6231888);
NFS_COPY_CODE(6222880);
using GameplayTriggerBaseTableStorage = NfsCodePtr[2];
NFS_COPY_RDATA(0x008A3A84)
const GameplayTriggerBaseTableStorage NFS_COPY_NAME(gameplayTriggerBaseTable) = {&nfs_code_6231888, &nfs_code_6222880};

NFS_COPY_CODE(6261392);
NFS_COPY_CODE(6257904);
using GameplayActivityBaseTableStorage = NfsCodePtr[2];
NFS_COPY_RDATA(0x008A3AE0)
const GameplayActivityBaseTableStorage NFS_COPY_NAME(gameplayActivityBaseTable) = {&nfs_code_6261392, &nfs_code_6257904};

}  // namespace nfs::copy
