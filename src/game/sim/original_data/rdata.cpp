// .rdata: sim.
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
#include "game/sim/activity_type_names.h"
#include "game/sim/world_update_name.h"
#include "game/sim/physics_runtime_symbols.h"
#include "game/sim/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/sim/player/scheduled_local_player.h"
#include "game/net/sessions/online_local_player.h"
#include "game/sim/activity.h"
#include "game/sim/entity.h"
#include "game/sim/player/extrapolated_player.h"

namespace nfs::copy {

NFS_COPY_RDATA(0x008B0648)
const Rdata_008B0648 NFS_COPY_NAME(pathFinderActivityName) = {"PathFinder", {}};
NFS_COPY_ALIAS(rdata_008B0648, pathFinderActivityName, 0);

NFS_COPY_RDATA(0x008B0654)
const Rdata_008B0654 NFS_COPY_NAME(gameplayActivityName) = {"GameplayActivity", {}};
NFS_COPY_ALIAS(rdata_008B0654, gameplayActivityName, 0);

NFS_COPY_RDATA(0x008911A8)
const WorldUpdateNameStorage NFS_COPY_NAME(worldUpdateName) = "WorldUpdate";
NFS_COPY_ALIAS(rdata_008911A8, worldUpdateName, 0);


NFS_COPY_CODE(8147456);

NFS_COPY_CODE(7265248);
NFS_COPY_CODE(7265392);

NFS_COPY_RDATA(0x008B0518)
const SimPublishedInterfaceTables NFS_COPY_NAME(simPublishedInterfaceTables) = {
    {
        &nfs_code_7265248, &nfs_code_8147456, &nfs_code_8147456, &nfs_code_8147456,
        &nfs_code_8147456, &nfs_code_8147456, &nfs_code_8147456, &nfs_code_8147456,
        &nfs_code_8147456, &nfs_code_8147456, &nfs_code_8147456, &nfs_code_8147456,
        &nfs_code_8147456, &nfs_code_8147456, &nfs_code_8147456, &nfs_code_8147456,
        &nfs_code_8147456, &nfs_code_8147456, &nfs_code_8147456, &nfs_code_8147456,
        &nfs_code_8147456, &nfs_code_8147456, &nfs_code_8147456, &nfs_code_8147456,
        &nfs_code_8147456, &nfs_code_8147456
    },
    {
        &nfs_code_7265392, &nfs_code_8147456, &nfs_code_8147456
    }
};
NFS_COPY_ALIAS(rdata_008B0518, simPublishedInterfaceTables, 0);

NFS_COPY_RDATA(0x008A380C)
const float NFS_COPY_NAME(speedingInfractionSpeed) = 80.5f;
NFS_COPY_ALIAS(rdata_008A380C, speedingInfractionSpeed, 0);

// Physical remnants belong to the removed run, not to the live EH object.
template <typename T, unsigned N>
struct __attribute__((packed)) RdataWithRemovedTail {
    T payload;
    uint8_t removed_tail[N];
};

NFS_COPY_CODE(4204768);
NFS_COPY_CODE(4204800);
NFS_COPY_CODE(4204832);
NFS_COPY_CODE(4204848);
NFS_COPY_CODE(4220416);
NFS_COPY_CODE(4220432);
NFS_COPY_CODE(4220464);
NFS_COPY_CODE(4220496);
NFS_COPY_CODE(4259264);
NFS_COPY_CODE(4259280);
NFS_COPY_CODE(4259296);
NFS_COPY_CODE(4893392);
NFS_COPY_CODE(4893408);
NFS_COPY_CODE(7242640);
NFS_COPY_CODE(7243584);
NFS_COPY_CODE(7243712);
NFS_COPY_CODE(7243728);
NFS_COPY_CODE(7248288);
NFS_COPY_CODE(7248320);
NFS_COPY_CODE(7248656);
NFS_COPY_CODE(7248672);
NFS_COPY_CODE(7248736);
NFS_COPY_CODE(7248752);
NFS_COPY_CODE(7248896);
NFS_COPY_CODE(7249088);
NFS_COPY_CODE(7249152);
NFS_COPY_CODE(7249200);
NFS_COPY_CODE(7249232);
NFS_COPY_CODE(7249264);
NFS_COPY_CODE(7261360);
NFS_COPY_CODE(7265552);
NFS_COPY_CODE(7269232);
NFS_COPY_CODE(7283312);
NFS_COPY_CODE(7283424);
NFS_COPY_CODE(7283568);
NFS_COPY_CODE(7302912);
NFS_COPY_CODE(7302960);
NFS_COPY_CODE(7306480);
NFS_COPY_CODE(7306624);
NFS_COPY_CODE(7307776);
NFS_COPY_CODE(7308208);
NFS_COPY_CODE(7308224);
NFS_COPY_CODE(7308240);
NFS_COPY_CODE(7308544);
NFS_COPY_CODE(7308560);
NFS_COPY_CODE(7308576);
NFS_COPY_CODE(7308592);
NFS_COPY_CODE(7308608);
NFS_COPY_CODE(7308624);
NFS_COPY_CODE(7308640);
NFS_COPY_CODE(7309184);
NFS_COPY_CODE(7311056);
NFS_COPY_CODE(7311072);
NFS_COPY_CODE(7311088);
NFS_COPY_CODE(7311104);
NFS_COPY_CODE(7311120);
NFS_COPY_CODE(7311136);
NFS_COPY_CODE(7311152);
NFS_COPY_CODE(7311168);
NFS_COPY_CODE(7311184);
NFS_COPY_CODE(7311200);
NFS_COPY_CODE(7311280);
NFS_COPY_CODE(7311296);
NFS_COPY_CODE(7311312);
NFS_COPY_CODE(7311328);
NFS_COPY_CODE(7311344);
NFS_COPY_CODE(7311360);
NFS_COPY_CODE(7311392);
NFS_COPY_CODE(7311440);
NFS_COPY_CODE(7311456);
NFS_COPY_CODE(7311696);
NFS_COPY_CODE(7311712);
NFS_COPY_CODE(7311744);
NFS_COPY_CODE(7311760);
NFS_COPY_CODE(7311776);
NFS_COPY_CODE(7311792);
NFS_COPY_CODE(7311808);
NFS_COPY_CODE(7312016);
NFS_COPY_CODE(7312064);
NFS_COPY_CODE(7312080);
NFS_COPY_CODE(7312096);
NFS_COPY_CODE(7312112);
NFS_COPY_CODE(7312128);
NFS_COPY_CODE(7312144);
NFS_COPY_CODE(7312160);
NFS_COPY_CODE(7312176);
NFS_COPY_CODE(7312192);
NFS_COPY_CODE(7312208);
NFS_COPY_CODE(7312224);
NFS_COPY_CODE(7312240);
NFS_COPY_CODE(7312256);
NFS_COPY_CODE(7312272);
NFS_COPY_CODE(7312288);
NFS_COPY_CODE(7312304);
NFS_COPY_CODE(7312320);
NFS_COPY_CODE(7312336);
NFS_COPY_CODE(7312352);
NFS_COPY_CODE(7312368);
NFS_COPY_CODE(7312384);
NFS_COPY_CODE(7312400);
NFS_COPY_CODE(7312416);
NFS_COPY_CODE(7312432);
NFS_COPY_CODE(7312448);
NFS_COPY_CODE(7312464);
NFS_COPY_CODE(7312480);
NFS_COPY_CODE(7312512);
NFS_COPY_CODE(7312560);
NFS_COPY_CODE(7312576);
NFS_COPY_CODE(7318544);
NFS_COPY_CODE(7323424);
NFS_COPY_CODE(7324848);
NFS_COPY_CODE(7324960);
NFS_COPY_CODE(7326224);
NFS_COPY_CODE(7326240);

NFS_COPY_RDATA(0x008A3810)
const float NFS_COPY_NAME(rdata_008A3810) = 67.0f;

NFS_COPY_RDATA(0x008A3814)
const float NFS_COPY_NAME(rdata_008A3814) = 89.4f;

NFS_COPY_RDATA(0x008B01A4)
const Rdata_008B01A4 NFS_COPY_NAME(rdata_008B01A4) = {
    0.000001f, {0x40490fdbu, 0x43000000u, 0x00000000u, 0x3b000000u}
};

NFS_COPY_RDATA(0x008B01B8)
const Rdata_008B01B8 NFS_COPY_NAME(rdata_008B01B8) = {25.0f, 0x41200000u};

NFS_COPY_RDATA(0x008B01C0)
const float NFS_COPY_NAME(rdata_008B01C0) = 30.0f;

NFS_COPY_RDATA(0x008B043C)
const Rdata_008B043C NFS_COPY_NAME(rdata_008B043C) = {
    &nfs_code_7243584, &nfs_code_4893392, &nfs_code_4893408, &nfs_code_7243728,
    &nfs_code_7243712, &nfs_code_7261360
};

NFS_COPY_RDATA(0x008B0608)
const Rdata_008B0608 NFS_COPY_NAME(rdata_008B0608) = {"heat_meter", 0x00};

NFS_COPY_RDATA(0x008B0614)
const Rdata_008B0614 NFS_COPY_NAME(rdata_008B0614) = "LocalPlayer";

NFS_COPY_RDATA(0x008B06C8)
const Rdata_008B06C8 NFS_COPY_NAME(rdata_008B06C8) = {
    "AIParkedCarSpawner", 0x00
};

NFS_COPY_RDATA(0x008B0798)
const Rdata_008B0798 NFS_COPY_NAME(rdata_008B0798) = {
    {
        &nfs_code_7306480, &nfs_code_8147456, &nfs_code_8147456,
        &nfs_code_8147456, &nfs_code_8147456, &nfs_code_8147456,
        &nfs_code_8147456, &nfs_code_8147456, &nfs_code_8147456,
        &nfs_code_8147456, &nfs_code_8147456, &nfs_code_8147456,
        &nfs_code_8147456, &nfs_code_8147456, &nfs_code_8147456,
        &nfs_code_8147456, &nfs_code_8147456, &nfs_code_8147456,
        &nfs_code_8147456, &nfs_code_8147456, &nfs_code_8147456,
        &nfs_code_7306624, &nfs_code_8147456, &nfs_code_8147456,
        &nfs_code_8147456, &nfs_code_8147456, &nfs_code_8147456,
        &nfs_code_8147456, &nfs_code_8147456, &nfs_code_8147456,
        &nfs_code_8147456, &nfs_code_7308240, &nfs_code_4259264,
        &nfs_code_4259280, &nfs_code_4220464, &nfs_code_4204832,
        &nfs_code_4204848, &nfs_code_4259296, &nfs_code_7308224,
        &nfs_code_7302912, &nfs_code_4204800, &nfs_code_4220432,
        &nfs_code_4220496, &nfs_code_7308208, &nfs_code_4204768,
        reinterpret_cast<NfsCodePtr>(&::nfs::sim::SimActivity::Delete), &nfs_code_4220416, &nfs_code_7308624,
        &nfs_code_7326224, &nfs_code_7326240, &nfs_code_7308640,
        &nfs_code_7242640, &nfs_code_7249088, &nfs_code_7308576,
        &nfs_code_7308608, &nfs_code_7249232, &nfs_code_7249264,
        &nfs_code_7308544, &nfs_code_7249200, &nfs_code_8147456,
        &nfs_code_7302960, &nfs_code_7324848, &nfs_code_7324960,
        &nfs_code_7308560, &nfs_code_7308592, &nfs_code_4204768,
        reinterpret_cast<NfsCodePtr>(&::nfs::sim::Entity::Delete), &nfs_code_4220416, &nfs_code_7249152,
        &nfs_code_7309184, &nfs_code_7269232
    },
    {}
};

NFS_COPY_RDATA(0x008B0B10)
const Rdata_008B0B10 NFS_COPY_NAME(rdata_008B0B10) = {
    {
        &nfs_code_7311344, &nfs_code_7311280, &nfs_code_7311168,
        &nfs_code_7311440, &nfs_code_7311456, &nfs_code_7248288,
        &nfs_code_7311104, &nfs_code_7311088, &nfs_code_7311120,
        &nfs_code_7248320, &nfs_code_7311056, &nfs_code_7311072,
        &nfs_code_7283424, &nfs_code_7311136, &nfs_code_7248736,
        &nfs_code_7248752, &nfs_code_7311184, &nfs_code_7248656,
        &nfs_code_7248672, &nfs_code_7311200, &nfs_code_7265552,
        &nfs_code_7311328, &nfs_code_7326224, &nfs_code_7326240,
        &nfs_code_7308640, &nfs_code_7323424, &nfs_code_7307776,
        &nfs_code_7308576, &nfs_code_7311312, &nfs_code_7249232,
        &nfs_code_7249264, &nfs_code_7311152, &nfs_code_7311360,
        &nfs_code_7311392, &nfs_code_7302960, &nfs_code_7324848,
        &nfs_code_7324960, &nfs_code_7308560, &nfs_code_7311296,
        &nfs_code_7283312, &nfs_code_7318544, &nfs_code_4220416,
        &nfs_code_7249152, &nfs_code_7311808, reinterpret_cast<NfsCodePtr>(&::nfs::sim::ScheduledLocalPlayer::AttachPhaseTarget),
        &nfs_code_7311696, &nfs_code_7311712, &nfs_code_7283568,
        &nfs_code_7311792, &nfs_code_7311280, &nfs_code_7311168,
        &nfs_code_7311440, &nfs_code_7311456, &nfs_code_7248288,
        &nfs_code_7311104, &nfs_code_7311088, &nfs_code_7311120,
        &nfs_code_7248320, &nfs_code_7311056, &nfs_code_7311072,
        &nfs_code_7283424, &nfs_code_7311136, &nfs_code_7248736,
        &nfs_code_7248752, &nfs_code_7311184, &nfs_code_7248656,
        &nfs_code_7248672, &nfs_code_7311200, &nfs_code_7265552,
        &nfs_code_7311776, &nfs_code_7326224, &nfs_code_7326240,
        &nfs_code_7308640, &nfs_code_7323424, &nfs_code_7307776,
        &nfs_code_7308576, &nfs_code_7311760, &nfs_code_7249232,
        &nfs_code_7249264, &nfs_code_7311152, &nfs_code_7311360,
        &nfs_code_7311392, &nfs_code_7302960, &nfs_code_7324848,
        &nfs_code_7324960, &nfs_code_7308560, &nfs_code_7311744,
        reinterpret_cast<NfsCodePtr>(&::nfs::net::OnlineLocalPlayer::OnTaskEntry), reinterpret_cast<NfsCodePtr>(&::nfs::sim::ScheduledLocalPlayer::Delete), &nfs_code_4220416,
        &nfs_code_7249152
    },
    {}
};

NFS_COPY_RDATA(0x008B0C80)
const Rdata_008B0C80 NFS_COPY_NAME(rdata_008B0C80) = {
    &nfs_code_7312448, &nfs_code_7312464, &nfs_code_7312288, &nfs_code_7312560,
    &nfs_code_7312576, &nfs_code_7312144, &nfs_code_7312160, &nfs_code_7312176,
    &nfs_code_7312192, &nfs_code_7312208, &nfs_code_7312112, &nfs_code_7312128,
    &nfs_code_7312224, &nfs_code_7312240, &nfs_code_7312256, &nfs_code_7312272,
    &nfs_code_7312304, &nfs_code_7312320, &nfs_code_7312336, &nfs_code_7312352,
    &nfs_code_7312368, &nfs_code_7312432, &nfs_code_7312016, &nfs_code_7312064,
    &nfs_code_7312080, &nfs_code_7312416, &nfs_code_7326224, &nfs_code_7326240,
    &nfs_code_7308640, &nfs_code_7242640, &nfs_code_7249088, &nfs_code_7308576,
    &nfs_code_7312400, &nfs_code_7249232, &nfs_code_7249264, &nfs_code_7312096,
    &nfs_code_7312480, &nfs_code_7312512, &nfs_code_7302960, &nfs_code_7324848,
    &nfs_code_7324960, &nfs_code_7308560, &nfs_code_7312384, &nfs_code_7248896,
    reinterpret_cast<NfsCodePtr>(&::nfs::sim::ExtrapolatedPlayer::Delete), &nfs_code_4220416, &nfs_code_7249152
};

NFS_COPY_RDATA(0x008E1DD8)
const Group_008E1DD8 NFS_COPY_NAME(group_008E1DD8) = {{}};





// Simulation interfaces and lifecycle records.
NFS_COPY_CODE(7242048);
NFS_COPY_CODE(7242144);
NFS_COPY_CODE(7242256);
NFS_COPY_CODE(7242448);
NFS_COPY_CODE(7242544);
NFS_COPY_CODE(7243248);
NFS_COPY_CODE(7243376);
NFS_COPY_CODE(7243392);
NFS_COPY_CODE(7253024);
NFS_COPY_CODE(7253168);
NFS_COPY_CODE(7253280);
NFS_COPY_CODE(7261328);
NFS_COPY_CODE(7278256);
NFS_COPY_CODE(7288848);
NFS_COPY_CODE(7288864);
NFS_COPY_CODE(7288880);
NFS_COPY_CODE(7288896);
NFS_COPY_CODE(7289120);
NFS_COPY_CODE(7289136);
NFS_COPY_CODE(7289152);
NFS_COPY_CODE(7289168);
NFS_COPY_CODE(7289424);
NFS_COPY_CODE(7289440);
NFS_COPY_CODE(7289456);
NFS_COPY_CODE(7289472);
NFS_COPY_CODE(7302304);
NFS_COPY_CODE(7305808);
NFS_COPY_CODE(7305840);
NFS_COPY_CODE(7305872);
NFS_COPY_CODE(7310512);

NFS_COPY_RDATA(0x008B03CC)
const Rdata_008B03CC NFS_COPY_NAME(rdata_008B03CC) = {
    &nfs_code_7242048, &nfs_code_8147456, &nfs_code_8147456, &nfs_code_8147456,
    &nfs_code_7242144, &nfs_code_8147456, &nfs_code_7242256, &nfs_code_8147456,
    &nfs_code_7242448, &nfs_code_8147456, &nfs_code_7242544, &nfs_code_8147456,
    &nfs_code_8147456, &nfs_code_7243248, &nfs_code_4893392, &nfs_code_4893408,
    &nfs_code_7243392, &nfs_code_7243376, &nfs_code_7261328
};

NFS_COPY_RDATA(0x008B05F4)
const Rdata_008B05F4 NFS_COPY_NAME(rdata_008B05F4) = {
    "SimStart", {}, {&nfs_code_7310512, &nfs_code_7278256}
};

NFS_COPY_RDATA(0x008B06E8)
const Rdata_008B06E8 NFS_COPY_NAME(rdata_008B06E8) = {
    &nfs_code_7305808, &nfs_code_7288880, &nfs_code_7288896, &nfs_code_7288848,
    &nfs_code_7288864, &nfs_code_7253024, &nfs_code_7305840, &nfs_code_7289152,
    &nfs_code_7289168, &nfs_code_7289120, &nfs_code_7289136, &nfs_code_7253168,
    &nfs_code_7305872, &nfs_code_7289456, &nfs_code_7289472, &nfs_code_7289424,
    &nfs_code_7289440, &nfs_code_7253280, &nfs_code_7302304, &nfs_code_8147456,
    &nfs_code_8147456, &nfs_code_8147456, &nfs_code_8147456
};

NFS_COPY_CODE(6928512);
NFS_COPY_CODE(7249328);

NFS_COPY_RDATA(0x008AAA10)
const sim::RigidBodyTypeName NFS_COPY_NAME(rigidBodyTypeName) = "RigidBody";
NFS_COPY_ALIAS(rdata_008AAA10, rigidBodyTypeName, 0);

NFS_COPY_RDATA(0x008AB398)
const sim::SimEffectLinkTable NFS_COPY_NAME(simEffectLinkTable) = {
    &nfs_code_6928512, &nfs_code_7249328,
};
NFS_COPY_ALIAS(rdata_008AB398, simEffectLinkTable, 0);

using SmackableFactoryNameStorage = char[12];
NFS_COPY_RDATA(0x008A7C9C)
const SmackableFactoryNameStorage NFS_COPY_NAME(smackableFactoryName) = "Smackable";
NFS_COPY_ALIAS(rdata_008A7C9C, smackableFactoryName, 0);

}  // namespace nfs::copy
