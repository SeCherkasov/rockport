// .rdata: init.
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
#include "game/init/build_locale_data.h"
#include "core/original_data/shared/objects.h"
#include "game/init/original_data/objects.h"
#include "game/message/sequencer/event_sequencer.h"

#include "game/message/names/event_names.h"

namespace nfs::init {

NFS_COPY_RDATA(0x008A8884)
constinit const BuildLocaleData NFS_COPY_NAME(buildLocaleData) = {
    "Release", "MW", "Nfs",
    "fi", "pl", "da", "sv", "nl", "es", "it", "de", "fr", "en", 0x00,
    "ja", "ko", "EN",
    "FI", "PL", "DK", "SE", "NL", "ES", "IT", "DE", "FR", "GB",
    "??", "KP", "US", 0x00
};
NFS_COPY_ALIAS(rdata_008A8884, buildLocaleData, 0);

}  // namespace nfs::init

namespace nfs::copy {

NFS_COPY_CODE(6465184);
NFS_COPY_CODE(6468848);
NFS_COPY_CODE(6468944);
NFS_COPY_CODE(6481936);
NFS_COPY_CODE(6482576);
NFS_COPY_CODE(6482848);
NFS_COPY_CODE(6487888);
NFS_COPY_CODE(6492144);
NFS_COPY_CODE(6496992);
NFS_COPY_CODE(6557248);
NFS_COPY_CODE(6557344);
NFS_COPY_CODE(6563328);
NFS_COPY_CODE(6566032);
NFS_COPY_CODE(6566048);
NFS_COPY_CODE(6566064);
NFS_COPY_CODE(6566080);
NFS_COPY_CODE(6569200);
NFS_COPY_CODE(6569248);
NFS_COPY_CODE(6574784);
NFS_COPY_CODE(6574800);
NFS_COPY_CODE(6574816);
NFS_COPY_CODE(6574832);
NFS_COPY_CODE(6574848);
NFS_COPY_CODE(6574864);
NFS_COPY_CODE(6574896);
NFS_COPY_CODE(6574928);
NFS_COPY_CODE(6574944);
NFS_COPY_CODE(6575040);
NFS_COPY_CODE(6575088);
NFS_COPY_CODE(6575168);
NFS_COPY_CODE(6575264);
NFS_COPY_CODE(6575376);
NFS_COPY_CODE(6575920);
NFS_COPY_CODE(6576128);
NFS_COPY_CODE(6576224);
NFS_COPY_CODE(6580144);
NFS_COPY_CODE(6580208);
NFS_COPY_CODE(6580304);
NFS_COPY_CODE(6582832);
NFS_COPY_CODE(6583376);
NFS_COPY_CODE(6584528);
NFS_COPY_CODE(6584592);
NFS_COPY_CODE(6584656);
NFS_COPY_CODE(6584720);
NFS_COPY_CODE(8147456);

NFS_COPY_RDATA(0x0089FBC4)
const Rdata_0089FBC4 NFS_COPY_NAME(rdata_0089FBC4) = {
    "EngageEventDialog.fng", {}
};

NFS_COPY_RDATA(0x008A3414)
const Rdata_008A3414 NFS_COPY_NAME(rdata_008A3414) = {
    "ASSERT  -- %s(%d)\012", {}
};

NFS_COPY_RDATA(0x008A671C)
const Rdata_008A671C NFS_COPY_NAME(rdata_008A671C) = {
    "EAccelerate", {&nfs_code_6465184, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EAddSMS)}
};

NFS_COPY_RDATA(0x008A697C)
const Rdata_008A697C NFS_COPY_NAME(rdata_008A697C) = {
    "ECollision", {}, {&nfs_code_6468848, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::ECommitAudioAssets)}
};

NFS_COPY_RDATA(0x008A6990)
const Rdata_008A6990 NFS_COPY_NAME(rdata_008A6990) = {
    "ECommitAudioAssets", {}, {&nfs_code_6468944, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::ECommitRenderAssets)}
};

NFS_COPY_RDATA(0x008A6CCC)
const Rdata_008A6CCC NFS_COPY_NAME(rdata_008A6CCC) = {
    "EGPSFinished", {}, {&nfs_code_6569200, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EGPSLost)}
};

NFS_COPY_RDATA(0x008A6DC0)
const Rdata_008A6DC0 NFS_COPY_NAME(rdata_008A6DC0) = {
    "EKillObject", {&nfs_code_6569248, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EKnockoutRacer)}
};

NFS_COPY_RDATA(0x008A7018)
const Rdata_008A7018 NFS_COPY_NAME(rdata_008A7018) = {
    "ENISPlayEffect", {}, {&nfs_code_6481936, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::ENISRain)}
};

NFS_COPY_RDATA(0x008A705C)
const Rdata_008A705C NFS_COPY_NAME(rdata_008A705C) = {
    "ENISRoadNoise", {}, {&nfs_code_6482576, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::ENISScreenFlash)}
};

NFS_COPY_RDATA(0x008A7084)
const Rdata_008A7084 NFS_COPY_NAME(rdata_008A7084) = {
    "ENISSteering", {}, {&nfs_code_6482848, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::ENISStopEffects)}
};

NFS_COPY_RDATA(0x008A7150)
const Rdata_008A7150 NFS_COPY_NAME(rdata_008A7150) = {
    "EPlayEndNIS", {&nfs_code_6557248, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EPlayerAirborne)}
};

NFS_COPY_RDATA(0x008A717C)
const Rdata_008A717C NFS_COPY_NAME(rdata_008A717C) = {
    "EPlayerShift", {}, {&nfs_code_6557344, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EPlayerTriggeredNOS)}
};

NFS_COPY_RDATA(0x008A7244)
const Rdata_008A7244 NFS_COPY_NAME(rdata_008A7244) = {
    "EQuitToFE", {}, {&nfs_code_6487888, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::ERaceSheetOff)}
};

NFS_COPY_RDATA(0x008A74B4)
const Rdata_008A74B4 NFS_COPY_NAME(rdata_008A74B4) = {
    "EShowMarketingScreen", {}, {&nfs_code_6492144, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EShowMessageScreen)}
};

NFS_COPY_RDATA(0x008A76C4)
const Rdata_008A76C4 NFS_COPY_NAME(rdata_008A76C4) = {
    "EUnPause", {}, {&nfs_code_6563328, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EVehicleDestroyed)}
};

NFS_COPY_RDATA(0x008A770C)
const Rdata_008A770C NFS_COPY_NAME(rdata_008A770C) = {
    "EWakeObject", {&nfs_code_6496992, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EWorldMapOff)}
};

NFS_COPY_RDATA(0x008A7800)
const Rdata_008A7800 NFS_COPY_NAME(rdata_008A7800) = {"ValueReached", {}, 0x00};

NFS_COPY_RDATA(0x008A7810)
const Rdata_008A7810 NFS_COPY_NAME(rdata_008A7810) = {"MilestoneName", {}};

NFS_COPY_RDATA(0x008A7884)
const Rdata_008A7884 NFS_COPY_NAME(rdata_008A7884) = {"TimeStep", {}, 0x00};

NFS_COPY_RDATA(0x008A7890)
const Rdata_008A7890 NFS_COPY_NAME(rdata_008A7890) = "SimTime";

NFS_COPY_RDATA(0x008A7A44)
const Rdata_008A7A44 NFS_COPY_NAME(rdata_008A7A44) = {"LEERTASTE", {}};

NFS_COPY_RDATA(0x008A7A50)
const Rdata_008A7A50 NFS_COPY_NAME(rdata_008A7A50) = {"LEER", {}};

NFS_COPY_RDATA(0x008A7A58)
const float NFS_COPY_NAME(rdata_008A7A58) = 32767.5f;

NFS_COPY_RDATA(0x008A7C90)
const Rdata_008A7C90 NFS_COPY_NAME(rdata_008A7C90) = {"Explosion", {}};

NFS_COPY_RDATA(0x008A7CE0)
const Rdata_008A7CE0 NFS_COPY_NAME(rdata_008A7CE0) = "Placing";

NFS_COPY_RDATA(0x008A7CE8)
const Rdata_008A7CE8 NFS_COPY_NAME(rdata_008A7CE8) = {"SpeedKmh", {}, 0x00};

NFS_COPY_RDATA(0x008A7CF4)
const Rdata_008A7CF4 NFS_COPY_NAME(rdata_008A7CF4) = {"TrapActivity", {}, 0x00};

NFS_COPY_RDATA(0x008A7D0C)
const Rdata_008A7D0C NFS_COPY_NAME(rdata_008A7D0C) = {"Param", {}, 0x00};

NFS_COPY_RDATA(0x008A7D14)
const Rdata_008A7D14 NFS_COPY_NAME(rdata_008A7D14) = {"CopHandle", {}};

NFS_COPY_RDATA(0x008A7D80)
const Rdata_008A7D80 NFS_COPY_NAME(rdata_008A7D80) = {"Moment", {}};

NFS_COPY_RDATA(0x008A7D88)
const Rdata_008A7D88 NFS_COPY_NAME(rdata_008A7D88) = {"Arrest", {}};

NFS_COPY_RDATA(0x008A7D90)
const Rdata_008A7D90 NFS_COPY_NAME(rdata_008A7D90) = {"Outro", {}};

NFS_COPY_RDATA(0x008A7DA8)
const Rdata_008A7DA8 NFS_COPY_NAME(rdata_008A7DA8) = {"RESTART_FAKE", {}};

NFS_COPY_RDATA(0x008A7DE0)
const float NFS_COPY_NAME(rdata_008A7DE0) = 17.647058f;

NFS_COPY_RDATA(0x008A7EB0)
const Rdata_008A7EB0 NFS_COPY_NAME(rdata_008A7EB0) = {
    "EventSequencerSystems", {}
};

NFS_COPY_RDATA(0x008A7EC8)
const Rdata_008A7EC8 NFS_COPY_NAME(rdata_008A7EC8) = {
    &nfs_code_6575376, &nfs_code_6574784, &nfs_code_6574800, &nfs_code_6574944,
    reinterpret_cast<NfsCodePtr>(&nfs::message::EventSequencer::DetachDefinition), &nfs_code_6574816, &nfs_code_6574832, &nfs_code_6574848,
    &nfs_code_6574864, &nfs_code_6574896, &nfs_code_6575264, &nfs_code_6575040,
    reinterpret_cast<NfsCodePtr>(&nfs::message::EventSequencer::RebindSystems), &nfs_code_6580208, &nfs_code_6580144, &nfs_code_6580304,
    &nfs_code_6575920, &nfs_code_6575088, &nfs_code_6575168, reinterpret_cast<NfsCodePtr>(&nfs::message::EventSequencer::StopAndFlushEntry),
    &nfs_code_6576128, &nfs_code_6576224, &nfs_code_6582832, &nfs_code_6574928
};

NFS_COPY_RDATA(0x008A7F28)
const Rdata_008A7F28 NFS_COPY_NAME(rdata_008A7F28) = {"this", {}};

NFS_COPY_RDATA(0x008A7F30)
const Rdata_008A7F30 NFS_COPY_NAME(rdata_008A7F30) = {
    &nfs_code_6583376, &nfs_code_8147456, &nfs_code_6584528, &nfs_code_6566048,
    &nfs_code_6584592, &nfs_code_6566064, &nfs_code_6584656, &nfs_code_6566080,
    &nfs_code_6584720, &nfs_code_6566032
};

NFS_COPY_RDATA(0x008A87C8)
const Rdata_008A87C8 NFS_COPY_NAME(rdata_008A87C8) = {"ChinaTraditional", {}};

NFS_COPY_RDATA(0x008A87DC)
const Rdata_008A87DC NFS_COPY_NAME(rdata_008A87DC) = {"China", {}};

NFS_COPY_RDATA(0x008A87E4)
const Rdata_008A87E4 NFS_COPY_NAME(rdata_008A87E4) = {"Thailand", {}};

NFS_COPY_RDATA(0x008A87F0)
const Rdata_008A87F0 NFS_COPY_NAME(rdata_008A87F0) = {"Japan", {}};

NFS_COPY_RDATA(0x008A87F8)
const Rdata_008A87F8 NFS_COPY_NAME(rdata_008A87F8) = {"Korea", {}};

NFS_COPY_RDATA(0x008A8800)
const Rdata_008A8800 NFS_COPY_NAME(rdata_008A8800) = {"EuropeSpan", {}};

NFS_COPY_RDATA(0x008A880C)
const Rdata_008A880C NFS_COPY_NAME(rdata_008A880C) = {"EuropeItal", {}};

NFS_COPY_RDATA(0x008A8818)
const Rdata_008A8818 NFS_COPY_NAME(rdata_008A8818) = {"EuropeGer", {}};

NFS_COPY_RDATA(0x008A8824)
const Rdata_008A8824 NFS_COPY_NAME(rdata_008A8824) = {"EuropeFr", {}};

NFS_COPY_RDATA(0x008A8830)
const Rdata_008A8830 NFS_COPY_NAME(rdata_008A8830) = {"EuropeEng", {}};

NFS_COPY_RDATA(0x008A883C)
const Rdata_008A883C NFS_COPY_NAME(rdata_008A883C) = {"Europe", {}};

NFS_COPY_RDATA(0x008A8844)
const Rdata_008A8844 NFS_COPY_NAME(rdata_008A8844) = {
    "America", 0x00004843u, 0x00004854u, 0x0000504au, 0x00004f4bu, 0x00005545u,
    0x0000414eu
};

NFS_COPY_RDATA(0x008A8864)
const Rdata_008A8864 NFS_COPY_NAME(rdata_008A8864) = {"SLUS_21267", {}};

NFS_COPY_RDATA(0x008A8870)
const Rdata_008A8870 NFS_COPY_NAME(rdata_008A8870) = {"SLUS_21351", {}};

NFS_COPY_RDATA(0x008A887C)
const Rdata_008A887C NFS_COPY_NAME(rdata_008A887C) = {".exe", {}};

NFS_COPY_RDATA(0x008A88FC)
const Rdata_008A88FC NFS_COPY_NAME(rdata_008A88FC) = "SKU_UNKNOWN";

NFS_COPY_RDATA(0x008A8908)
const Rdata_008A8908 NFS_COPY_NAME(rdata_008A8908) = {"14705", {}};

NFS_COPY_RDATA(0x008A8918)
const Rdata_008A8918 NFS_COPY_NAME(rdata_008A8918) = "NFSMWNA";

NFS_COPY_RDATA(0x008A89D0)
const Rdata_008A89D0 NFS_COPY_NAME(rdata_008A89D0) = {"%d.%d", {}};

NFS_COPY_RDATA(0x008A89D8)
const Rdata_008A89D8 NFS_COPY_NAME(rdata_008A89D8) = {"%d.%d.%d", {}};

NFS_COPY_RDATA(0x008A8AE4)
const float NFS_COPY_NAME(rdata_008A8AE4) = 0.00027777778f;

NFS_COPY_RDATA(0x008A8C14)
const Rdata_008A8C14 NFS_COPY_NAME(rdata_008A8C14) = {
    "    %-40s  Size = %dK\015\012",
};

NFS_COPY_RDATA(0x008A8D68)
const Rdata_008A8D68 NFS_COPY_NAME(rdata_008A8D68) = {
    "GameFlowLoadingFrontEndPart2", {}
};

NFS_COPY_RDATA(0x008A8D88)
const Rdata_008A8D88 NFS_COPY_NAME(rdata_008A8D88) = {
    "GameFlowWaitForExitDemoResourcesLoaded", {}
};

NFS_COPY_RDATA(0x008A8F60)
const Rdata_008A8F60 NFS_COPY_NAME(rdata_008A8F60) = {
    "GLOBAL\\GLOBALA.BUN", {}
};

NFS_COPY_RDATA(0x008A90CC)
const Rdata_008A90CC NFS_COPY_NAME(rdata_008A90CC) = "FRONTEND\\FRONTB.BUN";

NFS_COPY_RDATA(0x008A90E0)
const Rdata_008A90E0 NFS_COPY_NAME(rdata_008A90E0) = {
    "GameFlowLoadingFrontEndPart1", {}
};

NFS_COPY_RDATA(0x008A9100)
const Rdata_008A9100 NFS_COPY_NAME(rdata_008A9100) = "FRONTEND\\FRONTB.LZC";

NFS_COPY_RDATA(0x008A9114)
const Rdata_008A9114 NFS_COPY_NAME(rdata_008A9114) = "FRONTEND\\FRONTA.BUN";

NFS_COPY_RDATA(0x008A91F4)
const Rdata_008A91F4 NFS_COPY_NAME(rdata_008A91F4) = {
    "TrackLoader::LoadHandler", {}
};

NFS_COPY_RDATA(0x008A9210)
const Rdata_008A9210 NFS_COPY_NAME(rdata_008A9210) =
    "Global\\InGameMemoryFile.bin";

NFS_COPY_RDATA(0x008B66AC)
const Rdata_008B66AC NFS_COPY_NAME(rdata_008B66AC) = {"AutomaticLogin", {}};

NFS_COPY_RDATA(0x008B66BC)
const Rdata_008B66BC NFS_COPY_NAME(rdata_008B66BC) = "NetworkGameName";

NFS_COPY_RDATA(0x008B66CC)
const Rdata_008B66CC NFS_COPY_NAME(rdata_008B66CC) = {"NetworkPersona", {}};

NFS_COPY_RDATA(0x008B66DC)
const Rdata_008B66DC NFS_COPY_NAME(rdata_008B66DC) = {"NetworkPasswd", {}};

NFS_COPY_RDATA(0x008B66EC)
const Rdata_008B66EC NFS_COPY_NAME(rdata_008B66EC) = "LobbyServerPort";

NFS_COPY_RDATA(0x008B66FC)
const Rdata_008B66FC NFS_COPY_NAME(rdata_008B66FC) = {"NetworkLobbyPort", {}};

NFS_COPY_RDATA(0x008B6710)
const Rdata_008B6710 NFS_COPY_NAME(rdata_008B6710) = "LobbyServerAddr";

NFS_COPY_RDATA(0x008B6720)
const Rdata_008B6720 NFS_COPY_NAME(rdata_008B6720) = {"NetworkLobbyIP", {}};

NFS_COPY_RDATA(0x008B6730)
const Rdata_008B6730 NFS_COPY_NAME(rdata_008B6730) = {"NetworkUseLobbies", {}};

NFS_COPY_RDATA(0x008B6744)
const Rdata_008B6744 NFS_COPY_NAME(rdata_008B6744) = "NetworkUserName";

NFS_COPY_RDATA(0x008B6754)
const Rdata_008B6754 NFS_COPY_NAME(rdata_008B6754) = {"NetworkDebug", {}};

NFS_COPY_RDATA(0x008B6764)
const Rdata_008B6764 NFS_COPY_NAME(rdata_008B6764) = "DIAGNOSTICLEVEL";

NFS_COPY_RDATA(0x008B6774)
const Rdata_008B6774 NFS_COPY_NAME(rdata_008B6774) = {"CLIENTIP%d", {}};

NFS_COPY_RDATA(0x008B6780)
const Rdata_008B6780 NFS_COPY_NAME(rdata_008B6780) = {"SERVERPORT", {}};

NFS_COPY_RDATA(0x008B678C)
const Rdata_008B678C NFS_COPY_NAME(rdata_008B678C) = {"SERVERIP", {}};

NFS_COPY_RDATA(0x008B6798)
const Rdata_008B6798 NFS_COPY_NAME(rdata_008B6798) = {"NUMCLIENTCARS", {}};

NFS_COPY_RDATA(0x008B67A8)
const Rdata_008B67A8 NFS_COPY_NAME(rdata_008B67A8) = {"ISSERVER", {}};

NFS_COPY_RDATA(0x008B67B4)
const Rdata_008B67B4 NFS_COPY_NAME(rdata_008B67B4) = "NEWCARSMOOTHING";

NFS_COPY_RDATA(0x008B67C4)
const Rdata_008B67C4 NFS_COPY_NAME(rdata_008B67C4) = {"AICONTROL", {}};

NFS_COPY_RDATA(0x008B67D0)
const Rdata_008B67D0 NFS_COPY_NAME(rdata_008B67D0) = "ONLINEDEBUGDRAW";

NFS_COPY_RDATA(0x008B67E0)
const Rdata_008B67E0 NFS_COPY_NAME(rdata_008B67E0) = {"DOSCREENPRINTF", {}};

NFS_COPY_RDATA(0x008B67F0)
const Rdata_008B67F0 NFS_COPY_NAME(rdata_008B67F0) = {"GAMESPEED", {}};

NFS_COPY_RDATA(0x008B67FC)
const Rdata_008B67FC NFS_COPY_NAME(rdata_008B67FC) = {"USERECORDABLE", {}};

NFS_COPY_RDATA(0x008B680C)
const Rdata_008B680C NFS_COPY_NAME(rdata_008B680C) = {"ONLINEENABLED", {}};

NFS_COPY_RDATA(0x008B681C)
const Rdata_008B681C NFS_COPY_NAME(rdata_008B681C) = "FORCECLIENTSHUTDOWN";

NFS_COPY_RDATA(0x008B6830)
const Rdata_008B6830 NFS_COPY_NAME(rdata_008B6830) = {"SKIPMOVIES", {}};

NFS_COPY_RDATA(0x008B683C)
const Rdata_008B683C NFS_COPY_NAME(rdata_008B683C) = {"SKIPFETRACKNUMBER", {}};

NFS_COPY_RDATA(0x008B6850)
const Rdata_008B6850 NFS_COPY_NAME(rdata_008B6850) = {"SKIPFENUMLAPS", {}};

NFS_COPY_RDATA(0x008B6860)
const Rdata_008B6860 NFS_COPY_NAME(rdata_008B6860) = "SKIPFENUMAICARS";

NFS_COPY_RDATA(0x008B6870)
const Rdata_008B6870 NFS_COPY_NAME(rdata_008B6870) = "SKIPFEPLAYERCAR";

NFS_COPY_RDATA(0x008B6880)
const Rdata_008B6880 NFS_COPY_NAME(rdata_008B6880) = {"SKIPFE", {}};

NFS_COPY_RDATA(0x008D996C)
const Group_008D996C NFS_COPY_NAME(group_008D996C) = {{}};

NFS_COPY_RDATA(0x008A8910)
const Rdata_008A8910 NFS_COPY_NAME(buildGameName) = {"NFSMW", {}};
NFS_COPY_ALIAS(rdata_008A8910, buildGameName, 0);

NFS_COPY_RDATA(0x008A927C)
const Rdata_008A927C NFS_COPY_NAME(buildIdentityDateText) = {"11/30/05", {}};
NFS_COPY_ALIAS(rdata_008A927C, buildIdentityDateText, 0);

NFS_COPY_CODE(6562752);
using SpawnSmackableEventBaseTableStorage = NfsCodePtr[2];
NFS_COPY_RDATA(0x008A7CA8)
const SpawnSmackableEventBaseTableStorage NFS_COPY_NAME(spawnSmackableEventBaseTable) = {&nfs_code_6562752, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::ESpawnSmackable)};

NFS_COPY_CODE(6558960);
using PlayRaceNisEventBaseTableStorage = NfsCodePtr[2];
NFS_COPY_RDATA(0x008A7D98)
const PlayRaceNisEventBaseTableStorage NFS_COPY_NAME(playRaceNisEventBaseTable) = {&nfs_code_6558960, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EPlayRaceNIS)};
NFS_COPY_ALIAS(rdata_008A7D98, playRaceNisEventBaseTable, 0);

using UnknownBuildRegionTextStorage = char[28];
NFS_COPY_RDATA(0x008A87AC)
const UnknownBuildRegionTextStorage NFS_COPY_NAME(unknownBuildRegionText) = "Unknown BUILD_REGION_xxxx";

using TrackLoaderUnloadQueueTagStorage = char[20];
NFS_COPY_RDATA(0x008A8EF8)
const TrackLoaderUnloadQueueTagStorage NFS_COPY_NAME(trackLoaderUnloadQueueTag) = "TrackLoader::Unload";

}  // namespace nfs::copy
