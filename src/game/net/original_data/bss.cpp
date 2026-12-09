// Zero-filled .data: net.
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
#include "game/net/sessions/online_manager_storage.h"
#include "game/net/legacy/vehicle_fragment_keys.h"
#include "game/net/original_data/lan_server_slots.h"
#include "game/net/rooms/request_storage.h"
#include "game/net/sessions/runtime_storage.h"
#include "game/net/original_data/objects.h"
#include "game/containers/linked_list.h"
#include "game/net/rooms/lobby_channel_subscription.h"
#include "game/net/stats/race_countdown_notices.h"

namespace nfs::copy {

NFS_COPY_BSS(0x009B0FA0)
constinit Bss_009B0FA0 NFS_COPY_NAME(onlineManagerStorage) = {};
NFS_COPY_ALIAS(bss_009B0FA0, onlineManagerStorage, 0);

}  // namespace nfs::copy

namespace nfs::copy {

NFS_COPY_BSS(0x009B08E8)
constinit uint32_t NFS_COPY_NAME(lanServerModuleHandle) = {};
NFS_COPY_ALIAS(bss_009B08E8, lanServerModuleHandle, 0);

NFS_COPY_BSS(0x009B08EC)
constinit NfsCodePtr NFS_COPY_NAME(lanServerStartEntry) = {};
NFS_COPY_ALIAS(bss_009B08EC, lanServerStartEntry, 0);

NFS_COPY_BSS(0x009B08F0)
constinit uint32_t NFS_COPY_NAME(lanServerStopEntry) = {};
NFS_COPY_ALIAS(bss_009B08F0, lanServerStopEntry, 0);

NFS_COPY_BSS(0x009B08F4)
constinit uint32_t NFS_COPY_NAME(lanServerIsRunningEntry) = {};
NFS_COPY_ALIAS(bss_009B08F4, lanServerIsRunningEntry, 0);

}  // namespace nfs::copy

namespace nfs::net {

namespace detail {
NFS_COPY_BSS(0x009B41C8)
constinit RaceCountdownNotices NFS_COPY_NAME(raceCountdownNotices) = {};
NFS_COPY_ALIAS(bss_009B41C8, raceCountdownNotices, 0);
NFS_COPY_ALIAS(bss_009B41C9, raceCountdownNotices, 1);
NFS_COPY_ALIAS(group_009B41C8, raceCountdownNotices, 0);
}  // namespace detail

NFS_COPY_BSS(0x009B5A94)
constinit containers::RingLinks NFS_COPY_NAME(fragmentCollectorRing) = {};
NFS_COPY_ALIAS(bss_009B5A94, fragmentCollectorRing, 0x00);
NFS_COPY_ALIAS(bss_009B5A98, fragmentCollectorRing, 0x04);

NFS_COPY_BSS(0x009B93E4)
constinit LobbyChannelSubscriptionStorage NFS_COPY_NAME(lobbyChannelSubscriptionStorage) = {};
NFS_COPY_ALIAS(bss_009B93E4, lobbyChannelSubscriptionStorage, 0x00);
NFS_COPY_ALIAS(bss_009B93E8, lobbyChannelSubscriptionStorage, 0x04);
NFS_COPY_ALIAS(bss_009B93EC, lobbyChannelSubscriptionStorage, 0x08);
NFS_COPY_ALIAS(bss_009B93F0, lobbyChannelSubscriptionStorage, 0x0c);

}  // namespace nfs::net

namespace nfs::copy {

NFS_COPY_BSS(0x009B4438)
constinit LobbyRequestCounter NFS_COPY_NAME(lobbyRequestCounter) = {};
NFS_COPY_ALIAS(bss_009B4438, lobbyRequestCounter, 0);

NFS_COPY_BSS(0x009B441C)
constinit thread::SystemMutex NFS_COPY_NAME(lobbyRequestMutex) = {};
NFS_COPY_ALIAS(bss_009B441C, lobbyRequestMutex, 0);

NFS_COPY_BSS(0x009B4230)
constinit unsigned NFS_COPY_NAME(networkSessionEntryCount) = {};
NFS_COPY_ALIAS(bss_009B4230, networkSessionEntryCount, 0);

NFS_COPY_BSS(0x009B4224)
constinit ForceClientShutdown NFS_COPY_NAME(forceClientShutdown) = {};
NFS_COPY_ALIAS(bss_009B4224, forceClientShutdown, 0);

NFS_COPY_BSS(0x009B4220)
constinit unsigned NFS_COPY_NAME(networkSessionPumpState) = {};
NFS_COPY_ALIAS(bss_009B4220, networkSessionPumpState, 0);

NFS_COPY_BSS(0x009B41EC)
constinit unsigned NFS_COPY_NAME(challengeInvitationPending) = {};
NFS_COPY_ALIAS(bss_009B41EC, challengeInvitationPending, 0);

NFS_COPY_BSS(0x009B4174)
constinit unsigned NFS_COPY_NAME(networkUseLobbies) = {};
NFS_COPY_ALIAS(bss_009B4174, networkUseLobbies, 0);

NFS_COPY_BSS(0x009B416C)
constinit unsigned NFS_COPY_NAME(networkServerMode) = {};
NFS_COPY_ALIAS(bss_009B416C, networkServerMode, 0);

NFS_COPY_BSS(0x009B40F8)
constinit ConfiguredClientAddresses NFS_COPY_NAME(configuredClientAddresses) = {};
NFS_COPY_ALIAS(bss_009B40F8, configuredClientAddresses, 0);

NFS_COPY_BSS(0x009B40D8)
constinit NetworkClockEpoch NFS_COPY_NAME(networkClockEpoch) = {};
NFS_COPY_ALIAS(bss_009B40D8, networkClockEpoch, 0);

NFS_COPY_BSS(0x009B40B0)
constinit ::nfs::thread::EventStorage NFS_COPY_NAME(bss_009B40B0) = {};

NFS_COPY_BSS(0x009B40E4)
constinit ::nfs::thread::EventStorage NFS_COPY_NAME(bss_009B40E4) = {};

NFS_COPY_BSS(0x00913BF8)
uint32_t NFS_COPY_NAME(bss_00913BF8) = {};

NFS_COPY_BSS(0x00913BFC)
uint32_t NFS_COPY_NAME(bss_00913BFC) = {};

NFS_COPY_BSS(0x00913C00)
uint32_t NFS_COPY_NAME(bss_00913C00) = {};

NFS_COPY_BSS(0x00913C04)
uint32_t NFS_COPY_NAME(bss_00913C04) = {};

NFS_COPY_BSS(0x00913C08)
uint32_t NFS_COPY_NAME(bss_00913C08) = {};

NFS_COPY_BSS(0x00913C0C)
uint32_t NFS_COPY_NAME(bss_00913C0C) = {};

NFS_COPY_BSS(0x00913C10)
uint32_t NFS_COPY_NAME(bss_00913C10) = {};

NFS_COPY_BSS(0x00913C14)
Bss_00913C14 NFS_COPY_NAME(bss_00913C14) = {};

NFS_COPY_BSS(0x0092046C)
uint32_t NFS_COPY_NAME(bss_0092046C) = {};

NFS_COPY_BSS(0x00920470)
uint32_t NFS_COPY_NAME(bss_00920470) = {};

NFS_COPY_BSS(0x00920474)
uint32_t NFS_COPY_NAME(bss_00920474) = {};

NFS_COPY_BSS(0x00920478)
Bss_00920478 NFS_COPY_NAME(bss_00920478) = {};

NFS_COPY_BSS(0x00926114)
uint32_t NFS_COPY_NAME(bss_00926114) = {};

NFS_COPY_BSS(0x0092C6CC)
uint32_t NFS_COPY_NAME(bss_0092C6CC) = {};

NFS_COPY_BSS(0x0092C6D0)
uint32_t NFS_COPY_NAME(bss_0092C6D0) = {};

NFS_COPY_BSS(0x0092C6D4)
uint32_t NFS_COPY_NAME(bss_0092C6D4) = {};

NFS_COPY_BSS(0x0092C6D8)
Bss_0092C6D8 NFS_COPY_NAME(bss_0092C6D8) = {};

NFS_COPY_BSS(0x0092C6E4)
uint32_t NFS_COPY_NAME(bss_0092C6E4) = {};

NFS_COPY_BSS(0x0092C6E8)
uint32_t NFS_COPY_NAME(bss_0092C6E8) = {};

NFS_COPY_BSS(0x0092C6EC)
uint32_t NFS_COPY_NAME(bss_0092C6EC) = {};

NFS_COPY_BSS(0x0092C6F0)
uint32_t NFS_COPY_NAME(bss_0092C6F0) = {};

NFS_COPY_BSS(0x00938644)
uint32_t NFS_COPY_NAME(bss_00938644) = {};

NFS_COPY_BSS(0x00938648)
uint32_t NFS_COPY_NAME(bss_00938648) = {};

NFS_COPY_BSS(0x0093864C)
uint32_t NFS_COPY_NAME(bss_0093864C) = {};

NFS_COPY_BSS(0x00938650)
uint32_t NFS_COPY_NAME(bss_00938650) = {};

NFS_COPY_BSS(0x00938654)
uint32_t NFS_COPY_NAME(bss_00938654) = {};

NFS_COPY_BSS(0x00938658)
uint32_t NFS_COPY_NAME(bss_00938658) = {};

NFS_COPY_BSS(0x0093865C)
uint32_t NFS_COPY_NAME(bss_0093865C) = {};

NFS_COPY_BSS(0x00938660)
uint32_t NFS_COPY_NAME(bss_00938660) = {};

NFS_COPY_BSS(0x00938664)
uint32_t NFS_COPY_NAME(bss_00938664) = {};

NFS_COPY_BSS(0x00938668)
uint32_t NFS_COPY_NAME(bss_00938668) = {};

NFS_COPY_BSS(0x00938670)
constinit VehicleFragmentKeyStorage NFS_COPY_NAME(vehicleFragmentKeyStorage) = {};
NFS_COPY_ALIAS(bss_00938670, vehicleFragmentKeyStorage, 0);

NFS_COPY_BSS(0x0093866C)
uint32_t NFS_COPY_NAME(bss_0093866C) = {};

NFS_COPY_BSS(0x0093867C)
uint32_t NFS_COPY_NAME(bss_0093867C) = {};

NFS_COPY_BSS(0x00938680)
uint32_t NFS_COPY_NAME(bss_00938680) = {};

NFS_COPY_BSS(0x00938684)
uint32_t NFS_COPY_NAME(bss_00938684) = {};

NFS_COPY_BSS(0x00938688)
uint32_t NFS_COPY_NAME(bss_00938688) = {};

NFS_COPY_BSS(0x0093868C)
uint32_t NFS_COPY_NAME(bss_0093868C) = {};

NFS_COPY_BSS(0x00938690)
uint32_t NFS_COPY_NAME(bss_00938690) = {};

NFS_COPY_BSS(0x00938694)
uint32_t NFS_COPY_NAME(bss_00938694) = {};

NFS_COPY_BSS(0x00938698)
uint32_t NFS_COPY_NAME(bss_00938698) = {};

NFS_COPY_BSS(0x00988ED4)
uint32_t NFS_COPY_NAME(bss_00988ED4) = {};

NFS_COPY_BSS(0x00988ED8)
uint32_t NFS_COPY_NAME(bss_00988ED8) = {};

NFS_COPY_BSS(0x00988EDC)
uint32_t NFS_COPY_NAME(bss_00988EDC) = {};

NFS_COPY_BSS(0x00988EE0)
uint32_t NFS_COPY_NAME(bss_00988EE0) = {};

NFS_COPY_BSS(0x00988EE4)
uint32_t NFS_COPY_NAME(bss_00988EE4) = {};

NFS_COPY_BSS(0x00988EE8)
uint32_t NFS_COPY_NAME(bss_00988EE8) = {};

NFS_COPY_BSS(0x00988EEC)
uint32_t NFS_COPY_NAME(bss_00988EEC) = {};

NFS_COPY_BSS(0x00988EF0)
uint32_t NFS_COPY_NAME(bss_00988EF0) = {};

NFS_COPY_BSS(0x009B08A8)
OnlineRacerKeyStorage NFS_COPY_NAME(onlineRacerKeys) = {};
NFS_COPY_ALIAS(bss_009B08A8, onlineRacerKeys, 0);
NFS_COPY_ALIAS(bss_009B08AC, onlineRacerKeys, 4);
NFS_COPY_ALIAS(bss_009B08B0, onlineRacerKeys, 8);
NFS_COPY_ALIAS(bss_009B08B4, onlineRacerKeys, 0xc);
NFS_COPY_ALIAS(bss_009B08B8, onlineRacerKeys, 0x10);

NFS_COPY_BSS(0x009B36E4)
uint32_t NFS_COPY_NAME(bss_009B36E4) = {};

NFS_COPY_BSS(0x009B36E8)
uint32_t NFS_COPY_NAME(bss_009B36E8) = {};

NFS_COPY_BSS(0x009B36EC)
uint32_t NFS_COPY_NAME(bss_009B36EC) = {};

NFS_COPY_BSS(0x009B36F0)
uint32_t NFS_COPY_NAME(bss_009B36F0) = {};

NFS_COPY_BSS(0x009B36F4)
uint32_t NFS_COPY_NAME(bss_009B36F4) = {};

NFS_COPY_BSS(0x009B36F8)
uint32_t NFS_COPY_NAME(bss_009B36F8) = {};

NFS_COPY_BSS(0x009B36FC)
uint32_t NFS_COPY_NAME(bss_009B36FC) = {};

NFS_COPY_BSS(0x009B3700)
uint32_t NFS_COPY_NAME(bss_009B3700) = {};

NFS_COPY_BSS(0x009B3704)
uint32_t NFS_COPY_NAME(bss_009B3704) = {};

NFS_COPY_BSS(0x009B3708)
uint32_t NFS_COPY_NAME(bss_009B3708) = {};

NFS_COPY_BSS(0x009B370C)
uint32_t NFS_COPY_NAME(bss_009B370C) = {};

NFS_COPY_BSS(0x009B3710)
uint32_t NFS_COPY_NAME(bss_009B3710) = {};

NFS_COPY_BSS(0x009B3770)
uint32_t NFS_COPY_NAME(bss_009B3770) = {};

NFS_COPY_BSS(0x009B3774)
uint32_t NFS_COPY_NAME(bss_009B3774) = {};

NFS_COPY_BSS(0x009B3778)
uint32_t NFS_COPY_NAME(bss_009B3778) = {};

NFS_COPY_BSS(0x009B377C)
uint32_t NFS_COPY_NAME(bss_009B377C) = {};

NFS_COPY_BSS(0x009B3A74)
uint32_t NFS_COPY_NAME(bss_009B3A74) = {};

NFS_COPY_BSS(0x009B3A78)
uint32_t NFS_COPY_NAME(bss_009B3A78) = {};

NFS_COPY_BSS(0x009B3A7C)
uint32_t NFS_COPY_NAME(bss_009B3A7C) = {};

NFS_COPY_BSS(0x009B3A80)
uint32_t NFS_COPY_NAME(bss_009B3A80) = {};

NFS_COPY_BSS(0x009B3A84)
uint32_t NFS_COPY_NAME(bss_009B3A84) = {};

NFS_COPY_BSS(0x009B3A88)
uint32_t NFS_COPY_NAME(bss_009B3A88) = {};

NFS_COPY_BSS(0x009B3A8C)
uint32_t NFS_COPY_NAME(bss_009B3A8C) = {};

NFS_COPY_BSS(0x009B3A90)
Bss_009B3A90 NFS_COPY_NAME(bss_009B3A90) = {};

NFS_COPY_BSS(0x009B40A0)
uint32_t NFS_COPY_NAME(bss_009B40A0) = {};

NFS_COPY_BSS(0x009B40A4)
uint32_t NFS_COPY_NAME(bss_009B40A4) = {};

NFS_COPY_BSS(0x009B40A8)
uint32_t NFS_COPY_NAME(bss_009B40A8) = {};

NFS_COPY_BSS(0x009B40AC)
uint32_t NFS_COPY_NAME(bss_009B40AC) = {};

NFS_COPY_BSS(0x009B40E0)
uint32_t NFS_COPY_NAME(bss_009B40E0) = {};

NFS_COPY_BSS(0x009B40EC)
Bss_009B40EC NFS_COPY_NAME(bss_009B40EC) = {};

NFS_COPY_BSS(0x009B4168)
NfsPtr NFS_COPY_NAME(bss_009B4168) = {};

NFS_COPY_BSS(0x009B417C)
uint32_t NFS_COPY_NAME(bss_009B417C) = {};

NFS_COPY_BSS(0x009B41C4)
uint32_t NFS_COPY_NAME(bss_009B41C4) = {};

NFS_COPY_BSS(0x009B41CC)
Bss_009B41CC NFS_COPY_NAME(bss_009B41CC) = {};

NFS_COPY_BSS(0x009B41F0)
Bss_009B41F0 NFS_COPY_NAME(bss_009B41F0) = {};

NFS_COPY_BSS(0x009B41F8)
Bss_009B41F8 NFS_COPY_NAME(bss_009B41F8) = {};

NFS_COPY_BSS(0x009B41FC)
uint32_t NFS_COPY_NAME(bss_009B41FC) = {};

NFS_COPY_BSS(0x009B4200)
uint32_t NFS_COPY_NAME(bss_009B4200) = {};

NFS_COPY_BSS(0x009B4204)
uint32_t NFS_COPY_NAME(bss_009B4204) = {};

NFS_COPY_BSS(0x009B4208)
uint32_t NFS_COPY_NAME(bss_009B4208) = {};

NFS_COPY_BSS(0x009B420C)
uint32_t NFS_COPY_NAME(bss_009B420C) = {};

NFS_COPY_BSS(0x009B4210)
uint32_t NFS_COPY_NAME(bss_009B4210) = {};

NFS_COPY_BSS(0x009B4214)
uint32_t NFS_COPY_NAME(bss_009B4214) = {};

NFS_COPY_BSS(0x009B4218)
NfsPtr NFS_COPY_NAME(bss_009B4218) = {};

NFS_COPY_BSS(0x009B421C)
uint32_t NFS_COPY_NAME(bss_009B421C) = {};

NFS_COPY_BSS(0x009B4228)
Bss_009B4228 NFS_COPY_NAME(bss_009B4228) = {};

NFS_COPY_BSS(0x009B4234)
Bss_009B4234 NFS_COPY_NAME(bss_009B4234) = {};

NFS_COPY_BSS(0x009B42B8)
Bss_009B42B8 NFS_COPY_NAME(bss_009B42B8) = {};

NFS_COPY_BSS(0x009B42D4)
uint32_t NFS_COPY_NAME(bss_009B42D4) = {};

NFS_COPY_BSS(0x009B42D8)
Bss_009B42D8 NFS_COPY_NAME(bss_009B42D8) = {};

NFS_COPY_BSS(0x009B4440)
Bss_009B4440 NFS_COPY_NAME(bss_009B4440) = {};

NFS_COPY_BSS(0x009B45A8)
Bss_009B45A8 NFS_COPY_NAME(bss_009B45A8) = {};

NFS_COPY_BSS(0x009B46EC)
Bss_009B46EC NFS_COPY_NAME(bss_009B46EC) = {};

NFS_COPY_BSS(0x009B4708)
Bss_009B4708 NFS_COPY_NAME(bss_009B4708) = {};

NFS_COPY_BSS(0x009B4748)
uint32_t NFS_COPY_NAME(bss_009B4748) = {};

NFS_COPY_BSS(0x009B474C)
Bss_009B474C NFS_COPY_NAME(bss_009B474C) = {};

NFS_COPY_BSS(0x009B475C)
Bss_009B475C NFS_COPY_NAME(bss_009B475C) = {};

NFS_COPY_BSS(0x009B479C)
Bss_009B479C NFS_COPY_NAME(bss_009B479C) = {};

NFS_COPY_BSS(0x009B4B9C)
uint32_t NFS_COPY_NAME(bss_009B4B9C) = {};

NFS_COPY_BSS(0x009B4BA0)
Bss_009B4BA0 NFS_COPY_NAME(bss_009B4BA0) = {};

NFS_COPY_BSS(0x009B4BE0)
Bss_009B4BE0 NFS_COPY_NAME(bss_009B4BE0) = {};

NFS_COPY_BSS(0x009B5584)
uint32_t NFS_COPY_NAME(bss_009B5584) = {};

NFS_COPY_BSS(0x009B5588)
uint32_t NFS_COPY_NAME(bss_009B5588) = {};

NFS_COPY_BSS(0x009B558C)
Bss_009B558C NFS_COPY_NAME(bss_009B558C) = {};

NFS_COPY_BSS(0x009B55AC)
Bss_009B55AC NFS_COPY_NAME(bss_009B55AC) = {};

NFS_COPY_BSS(0x009B5644)
uint32_t NFS_COPY_NAME(bss_009B5644) = {};

NFS_COPY_BSS(0x009B5648)
Bss_009B5648 NFS_COPY_NAME(bss_009B5648) = {};

NFS_COPY_BSS(0x009B5658)
Bss_009B5658 NFS_COPY_NAME(bss_009B5658) = {};

NFS_COPY_BSS(0x009B57D8)
Bss_009B57D8 NFS_COPY_NAME(bss_009B57D8) = {};

NFS_COPY_BSS(0x009B584C)
uint32_t NFS_COPY_NAME(bss_009B584C) = {};

NFS_COPY_BSS(0x009B5850)
Bss_009B5850 NFS_COPY_NAME(bss_009B5850) = {};

NFS_COPY_BSS(0x009B5A90)
uint32_t NFS_COPY_NAME(bss_009B5A90) = {};

NFS_COPY_BSS(0x009B5A9C)
uint32_t NFS_COPY_NAME(bss_009B5A9C) = {};

NFS_COPY_BSS(0x009B5AA0)
uint32_t NFS_COPY_NAME(bss_009B5AA0) = {};

NFS_COPY_BSS(0x009B5AA4)
uint32_t NFS_COPY_NAME(bss_009B5AA4) = {};

NFS_COPY_BSS(0x009B5AA8)
Bss_009B5AA8 NFS_COPY_NAME(bss_009B5AA8) = {};

NFS_COPY_BSS(0x009B9414)
uint32_t NFS_COPY_NAME(bss_009B9414) = {};

NFS_COPY_BSS(0x009B9690)
Bss_009B9690 NFS_COPY_NAME(bss_009B9690) = {};

NFS_COPY_BSS(0x009B9698)
Bss_009B9698 NFS_COPY_NAME(bss_009B9698) = {};

NFS_COPY_BSS(0x009B9D0C)
uint32_t NFS_COPY_NAME(bss_009B9D0C) = {};

NFS_COPY_BSS(0x009B9D10)
uint32_t NFS_COPY_NAME(bss_009B9D10) = {};

NFS_COPY_BSS(0x009B9D14)
Bss_009B9D14 NFS_COPY_NAME(bss_009B9D14) = {};

NFS_COPY_BSS(0x009B9D28)
Bss_009B9D28 NFS_COPY_NAME(bss_009B9D28) = {};

NFS_COPY_BSS(0x009B9D2C)
FragmentRingHeads NFS_COPY_NAME(primaryFragmentRingHeads) = {};
NFS_COPY_ALIAS(bss_009B9D2C, primaryFragmentRingHeads, 0);
NFS_COPY_ALIAS(bss_009B9D30, primaryFragmentRingHeads, 4);
NFS_COPY_ALIAS(bss_009B9D34, primaryFragmentRingHeads, 8);
NFS_COPY_ALIAS(bss_009B9D38, primaryFragmentRingHeads, 0xc);

NFS_COPY_BSS(0x009B9D3C)
SecondaryFragmentRingHeads NFS_COPY_NAME(secondaryFragmentRingHeads) = {};
NFS_COPY_ALIAS(bss_009B9D3C, secondaryFragmentRingHeads, 0);
NFS_COPY_ALIAS(bss_009B9D40, secondaryFragmentRingHeads, 4);
NFS_COPY_ALIAS(bss_009B9D44, secondaryFragmentRingHeads, 8);
NFS_COPY_ALIAS(bss_009B9D48, secondaryFragmentRingHeads, 0xc);

NFS_COPY_BSS(0x009BB424)
NfsPtr NFS_COPY_NAME(bss_009BB424) = {};

NFS_COPY_BSS(0x009BB428)
Bss_009BB428 NFS_COPY_NAME(bss_009BB428) = {};


NFS_COPY_BSS(0x009C3620)
uint32_t NFS_COPY_NAME(bss_009C3620) = {};

NFS_COPY_BSS(0x009C3624)
uint32_t NFS_COPY_NAME(bss_009C3624) = {};

NFS_COPY_BSS(0x009C3628)
Bss_009C3628 NFS_COPY_NAME(bss_009C3628) = {};

NFS_COPY_BSS(0x009C36E4)
uint32_t NFS_COPY_NAME(bss_009C36E4) = {};

NFS_COPY_BSS(0x009C36E8)
uint32_t NFS_COPY_NAME(bss_009C36E8) = {};

NFS_COPY_BSS(0x009C36F8)
uint32_t NFS_COPY_NAME(bss_009C36F8) = {};

NFS_COPY_BSS(0x009C36FC)
NfsPtr NFS_COPY_NAME(bss_009C36FC) = {};

NFS_COPY_BSS(0x009C3700)
NfsPtr NFS_COPY_NAME(bss_009C3700) = {};

NFS_COPY_BSS(0x009C3704)
NfsPtr NFS_COPY_NAME(bss_009C3704) = {};

NFS_COPY_BSS(0x009C3708)
uint32_t NFS_COPY_NAME(bss_009C3708) = {};

NFS_COPY_BSS(0x009C370C)
uint32_t NFS_COPY_NAME(bss_009C370C) = {};

NFS_COPY_BSS(0x009C3710)
Bss_009C3710 NFS_COPY_NAME(bss_009C3710) = {};

NFS_COPY_BSS(0x009C3874)
uint32_t NFS_COPY_NAME(bss_009C3874) = {};

NFS_COPY_BSS(0x009C3878)
Bss_009C3878 NFS_COPY_NAME(bss_009C3878) = {};

NFS_COPY_BSS(0x009C3880)
Bss_009C3880 NFS_COPY_NAME(bss_009C3880) = {};

NFS_COPY_BSS(0x009C3CD8)
Bss_009C3CD8 NFS_COPY_NAME(bss_009C3CD8) = {};

NFS_COPY_BSS(0x009C3CFC)
NfsPtr NFS_COPY_NAME(bss_009C3CFC) = {};

NFS_COPY_BSS(0x009C3D00)
Bss_009C3D00 NFS_COPY_NAME(bss_009C3D00) = {};

NFS_COPY_BSS(0x009C3D08)
Bss_009C3D08 NFS_COPY_NAME(bss_009C3D08) = {};

NFS_COPY_BSS(0x009C3E10)
uint32_t NFS_COPY_NAME(bss_009C3E10) = {};

// The entropy pool no longer uses the first word. The independent calendar
// fallback still starts at +4 and retains its existing layout.
NFS_COPY_BSS(0x009C3E20)
Bss_009C3E20 NFS_COPY_NAME(bss_009C3E20) = {};

NFS_COPY_BSS(0x009C4F78)
Bss_009C4F78 NFS_COPY_NAME(bss_009C4F78) = {};

}  // namespace nfs::copy
