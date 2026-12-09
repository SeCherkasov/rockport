// .rdata: message.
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
#include "game/message/events/roadblock_event_name.h"
#include "game/message/names/shared_message_keys.h"
#include "game/message/original_data/low_rdata.h"
#include "game/message/events/behavior_transform_notice.h"
#include "game/message/original_data/objects.h"
#include "game/message/events/original_event_tables.h"
#include "core/original_data/shared/objects.h"
#include "game/message/events/e911_call_event.h"

#include "game/message/names/event_names.h"
#include "game/message/events/vector_event.h"
#include "game/init/events/reload_game_event.h"

#include "game/message/events/vehicle_events.h"

namespace nfs::copy {

NFS_COPY_RDATA(0x00892B90)
const Rdata_00892B90 NFS_COPY_NAME(roadblockDodgedEventName) = {"Dodged", {}};
NFS_COPY_ALIAS(rdata_00892B90, roadblockDodgedEventName, 0);

NFS_COPY_RDATA(0x00890FCC)
const message::EventMessageKey NFS_COPY_NAME(eventMessageKey) = "Event";
NFS_COPY_ALIAS(rdata_00890FCC, eventMessageKey, 0);

NFS_COPY_RDATA(0x00890BFC)
const message::SetTrafficSpeedMessageKey NFS_COPY_NAME(setTrafficSpeedMessageKey) = "MSetTrafficSpeed";
NFS_COPY_ALIAS(rdata_00890BFC, setTrafficSpeedMessageKey, 0);

NFS_COPY_CODE(6522128);
NFS_COPY_CODE(6519712);
NFS_COPY_CODE(6569024);

using fadeScreenOffEventDispatchSlots = NfsCodePtr[2];
NFS_COPY_RDATA(0x008A6C34)
const fadeScreenOffEventDispatchSlots NFS_COPY_NAME(fadeScreenOffEventDispatch) = {
    &nfs_code_6522128, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EFadeScreenOff),
};
NFS_COPY_ALIAS(rdata_008A6C34, fadeScreenOffEventDispatch, 0);

using aiEngineRevEventDispatchSlots = NfsCodePtr[2];
NFS_COPY_RDATA(0x008A7C10)
const aiEngineRevEventDispatchSlots NFS_COPY_NAME(aiEngineRevEventDispatch) = {
    &nfs_code_6519712, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EAIEngineRev),
};
NFS_COPY_ALIAS(rdata_008A7C10, aiEngineRevEventDispatch, 0);

NFS_COPY_CODE(8147456);

using eventClientDispatchSlots = NfsCodePtr[24];
NFS_COPY_RDATA(0x008A7E18)
const eventClientDispatchSlots NFS_COPY_NAME(eventClientDispatch) = {
    &nfs_code_6569024, &nfs_code_8147456, &nfs_code_8147456, &nfs_code_8147456,
    &nfs_code_8147456, &nfs_code_8147456, &nfs_code_8147456, &nfs_code_8147456,
    &nfs_code_8147456, &nfs_code_8147456, &nfs_code_8147456, &nfs_code_8147456,
    &nfs_code_8147456, &nfs_code_8147456, &nfs_code_8147456, &nfs_code_8147456,
    &nfs_code_8147456, &nfs_code_8147456, &nfs_code_8147456, &nfs_code_8147456,
    &nfs_code_8147456, &nfs_code_8147456, &nfs_code_8147456, &nfs_code_8147456,
};
NFS_COPY_ALIAS(rdata_008A7E18, eventClientDispatch, 0);

// Physical remnants belong to the removed run, not to the live EH object.
template <typename T, unsigned N>
struct __attribute__((packed)) RdataWithRemovedTail {
    T payload;
    uint8_t removed_tail[N];
};
// Keep only the alignment residue of the retired plans in this data run.
using CleanupAlignmentPadding = uint8_t[12];
NFS_COPY_CODE(8866000); // 0x008748D0: native resolver unwind action.
NFS_COPY_REF(rdata_008D6B30);
NFS_COPY_RDATA(0x008D6B30)
const Rdata_008D6B30 NFS_COPY_NAME(rdata_008D6B30) = {
    {{-1, nfs_code_8866000}},
    0x19930520u, 1, rdata_008D6B30_ref, 0, nullptr, 0, nullptr
};

NFS_COPY_CODE(8866112); // 0x00874940: native resolver unwind action.
NFS_COPY_REF(rdata_008D6B80);
NFS_COPY_RDATA(0x008D6B80)
const Rdata_008D6B80 NFS_COPY_NAME(rdata_008D6B80) = {
    {{-1, nfs_code_8866112}},
    0x19930520u, 1, rdata_008D6B80_ref, 0, nullptr, 0, nullptr
};


NFS_COPY_CODE(8866160); // 0x00874970: native resolver unwind action.
NFS_COPY_REF(rdata_008D6BA4);
// Restore 4 physical bytes after the removed run at 0x008D6BC8 (180 original bytes).
using Group_008D6BA4WithTail = RdataWithRemovedTail<Rdata_008D6BA4, 4>;
static_assert(sizeof(Group_008D6BA4WithTail) == sizeof(Rdata_008D6BA4) + 4);

NFS_COPY_RDATA(0x008D6BA4)
const Group_008D6BA4WithTail NFS_COPY_NAME(group_008D6BA4_with_tail) = {{
    {{-1, nfs_code_8866160}},
    0x19930520u, 1, rdata_008D6BA4_ref, 0, nullptr, 0, nullptr
}, {}};
NFS_COPY_ALIAS(rdata_008D6BA4, group_008D6BA4_with_tail, 0);

NFS_COPY_CODE(6059456);
NFS_COPY_CODE(6059472);
NFS_COPY_CODE(6118160);
NFS_COPY_CODE(6139392);
NFS_COPY_CODE(6139792);
NFS_COPY_CODE(6139808);
NFS_COPY_CODE(6139824);
NFS_COPY_CODE(6139840);
NFS_COPY_CODE(6139856);
NFS_COPY_CODE(6431072);
NFS_COPY_CODE(6431296);
NFS_COPY_CODE(6440032);
NFS_COPY_CODE(6453456);
NFS_COPY_CODE(6458640);
NFS_COPY_CODE(6458896);
NFS_COPY_CODE(6458928);
NFS_COPY_CODE(6468544);
NFS_COPY_CODE(6469248);
NFS_COPY_CODE(6470688);
NFS_COPY_CODE(6470864);
NFS_COPY_CODE(6471504);
NFS_COPY_CODE(6473296);
NFS_COPY_CODE(6473520);
NFS_COPY_CODE(6474592);
NFS_COPY_CODE(6478368);
NFS_COPY_CODE(6478576);
NFS_COPY_CODE(6478912);
NFS_COPY_CODE(6481088);
NFS_COPY_CODE(6481376);
NFS_COPY_CODE(6483328);
NFS_COPY_CODE(6488336);
NFS_COPY_CODE(6488576);
NFS_COPY_CODE(6489472);
NFS_COPY_CODE(6491328);
NFS_COPY_CODE(6491488);
NFS_COPY_CODE(6496032);
NFS_COPY_CODE(6496608);
NFS_COPY_CODE(6497088);
NFS_COPY_CODE(6505200);
NFS_COPY_CODE(6524000);
NFS_COPY_CODE(6532352);
NFS_COPY_CODE(6533264);
NFS_COPY_CODE(6555136);
NFS_COPY_CODE(6555184);
NFS_COPY_CODE(6555232);
NFS_COPY_CODE(6555280);
NFS_COPY_CODE(6555328);
NFS_COPY_CODE(6555376);
NFS_COPY_CODE(6555552);
NFS_COPY_CODE(6555968);
NFS_COPY_CODE(6556016);
NFS_COPY_CODE(6556336);
NFS_COPY_CODE(6559760);
NFS_COPY_CODE(6566096);
NFS_COPY_CODE(6568560);
NFS_COPY_CODE(6569520);
NFS_COPY_CODE(6569808);
NFS_COPY_CODE(6569856);
NFS_COPY_CODE(6572048);

NFS_COPY_RDATA(0x00890BE0)
const Rdata_00890BE0 NFS_COPY_NAME(rdata_00890BE0) = {"VehicleParams", {}};

NFS_COPY_RDATA(0x00890C24)
const Rdata_00890C24 NFS_COPY_NAME(rdata_00890C24) = "MUnspawnCop";

NFS_COPY_RDATA(0x00890C30)
const Rdata_00890C30 NFS_COPY_NAME(rdata_00890C30) = {
    "MSetCopAutoSpawnMode", {}
};

NFS_COPY_RDATA(0x00890C48)
const Rdata_00890C48 NFS_COPY_NAME(rdata_00890C48) = "MSetCopsEnabled";

NFS_COPY_RDATA(0x00890C58)
const Rdata_00890C58 NFS_COPY_NAME(rdata_00890C58) = {"MForcePursuitStart", {}};

NFS_COPY_RDATA(0x00890C6C)
const Rdata_00890C6C NFS_COPY_NAME(rdata_00890C6C) = {"MNotifyPlayerRep", {}};

NFS_COPY_RDATA(0x00890C80)
const Rdata_00890C80 NFS_COPY_NAME(rdata_00890C80) = {"MReqRoadBlock", {}};

NFS_COPY_RDATA(0x00890C90)
const Rdata_00890C90 NFS_COPY_NAME(rdata_00890C90) = {"MReqBackup", {}};

NFS_COPY_RDATA(0x00890C9C)
const Rdata_00890C9C NFS_COPY_NAME(rdata_00890C9C) = {"MBreakerStopCops", {}};

NFS_COPY_RDATA(0x00890CB0)
const Rdata_00890CB0 NFS_COPY_NAME(rdata_00890CB0) = {"MPerpEscaped", {}};

NFS_COPY_RDATA(0x00890CC0)
const Rdata_00890CC0 NFS_COPY_NAME(rdata_00890CC0) = {"MControlPathfinder", {}};

NFS_COPY_RDATA(0x00890D98)
const Rdata_00890D98 NFS_COPY_NAME(rdata_00890D98) = "MPerpBusted";

NFS_COPY_RDATA(0x00890E0C)
const Rdata_00890E0C NFS_COPY_NAME(rdata_00890E0C) = {
    0.71999997f, "MNotifyPursuitLength", {}
};

NFS_COPY_RDATA(0x00891228)
const Rdata_00891228 NFS_COPY_NAME(rdata_00891228) = "Request";

NFS_COPY_RDATA(0x00892EA0)
const Rdata_00892EA0 NFS_COPY_NAME(rdata_00892EA0) = {
    "XO_SpikeBelt_1b_DW_00", {}
};

NFS_COPY_RDATA(0x00892EB8)
const Rdata_00892EB8 NFS_COPY_NAME(rdata_00892EB8) = {"XO_Sawhorse_1b_00", {}};

NFS_COPY_RDATA(0x00892ECC)
const Rdata_00892ECC NFS_COPY_NAME(rdata_00892ECC) = "AIRoadBlock";

NFS_COPY_RDATA(0x00892ED8)
const Rdata_00892ED8 NFS_COPY_NAME(rdata_00892ED8) = {1.14f, "ReqDenied", {}};

NFS_COPY_RDATA(0x00892EE8)
const Rdata_00892EE8 NFS_COPY_NAME(rdata_00892EE8) = "Created";

NFS_COPY_RDATA(0x00894AF8)
const Rdata_00894AF8 NFS_COPY_NAME(rdata_00894AF8) = {"MICECameraFinished", {}};

NFS_COPY_RDATA(0x00894B0C)
const Rdata_00894B0C NFS_COPY_NAME(rdata_00894B0C) = {"MMiscSound", {}};

NFS_COPY_RDATA(0x00894B2C)
const Rdata_00894B2C NFS_COPY_NAME(rdata_00894B2C) = {"MJumpCut", {}};

NFS_COPY_RDATA(0x00895FFC)
const Rdata_00895FFC NFS_COPY_NAME(rdata_00895FFC) = {"eventNames", {}};

NFS_COPY_RDATA(0x00896008)
const Rdata_00896008 NFS_COPY_NAME(rdata_00896008) = {"eventMapping", {}};

NFS_COPY_RDATA(0x00896018)
const Rdata_00896018 NFS_COPY_NAME(rdata_00896018) = {"eventName", {}};

NFS_COPY_RDATA(0x00896024)
const Rdata_00896024 NFS_COPY_NAME(rdata_00896024) = {"csisEvent.", 0x00};

NFS_COPY_RDATA(0x00896030)
const Rdata_00896030 NFS_COPY_NAME(rdata_00896030) = {"event.", 0x00};

NFS_COPY_RDATA(0x00896814)
const Rdata_00896814 NFS_COPY_NAME(rdata_00896814) = {"MNotifyMusicFlow", {}};

NFS_COPY_RDATA(0x00896BC4)
const Rdata_00896BC4 NFS_COPY_NAME(rdata_00896BC4) = "MNotifyVehicleDestroyed";

NFS_COPY_RDATA(0x00896BDC)
const Rdata_00896BDC NFS_COPY_NAME(rdata_00896BDC) = {"MCountdownDone", {}};

NFS_COPY_RDATA(0x00896DA8)
const Rdata_00896DA8 NFS_COPY_NAME(rdata_00896DA8) = "MPursuitBreaker";

NFS_COPY_RDATA(0x008983D4)
const Rdata_008983D4 NFS_COPY_NAME(rdata_008983D4) = {"MAudioReflection", {}};

NFS_COPY_RDATA(0x0089B110)
const Rdata_0089B110 NFS_COPY_NAME(rdata_0089B110) = {
    "MNotifyRaceAbandoned", {}
};

NFS_COPY_RDATA(0x0089B174)
const Rdata_0089B174 NFS_COPY_NAME(rdata_0089B174) = {"MFlowReadyForOutro", {}};

NFS_COPY_RDATA(0x008A0664)
const Rdata_008A0664 NFS_COPY_NAME(rdata_008A0664) = {"MNotifyMessageDone", {}};

NFS_COPY_RDATA(0x008A0688)
const Rdata_008A0688 NFS_COPY_NAME(rdata_008A0688) = "MAcceptEnterCareerEvent";

NFS_COPY_RDATA(0x008A06A0)
const Rdata_008A06A0 NFS_COPY_NAME(rdata_008A06A0) = {
    "MDeclineEnterCareerEvent", {}
};

NFS_COPY_RDATA(0x008A06BC)
const Rdata_008A06BC NFS_COPY_NAME(rdata_008A06BC) = {
    "MNotifyMovieFinished", {}
};

NFS_COPY_RDATA(0x008A34C0)
const Rdata_008A34C0 NFS_COPY_NAME(rdata_008A34C0) = {
    0.3333333f, {&nfs_code_6118160, &nfs_code_6059456, &nfs_code_6059472}
};

NFS_COPY_RDATA(0x008A381C)
const Rdata_008A381C NFS_COPY_NAME(rdata_008A381C) = {
    &nfs_code_6139392, &nfs_code_8147456, &nfs_code_8147456, &nfs_code_8147456,
    &nfs_code_8147456, &nfs_code_6139856, &nfs_code_6139792, &nfs_code_6139808,
    &nfs_code_6139824, &nfs_code_6139840
};

NFS_COPY_RDATA(0x008A3844)
const Rdata_008A3844 NFS_COPY_NAME(rdata_008A3844) = {"MTriggerEnter", {}};

NFS_COPY_RDATA(0x008A3854)
const Rdata_008A3854 NFS_COPY_NAME(rdata_008A3854) = {"MTriggerExit", {}};

NFS_COPY_RDATA(0x008A3864)
const Rdata_008A3864 NFS_COPY_NAME(rdata_008A3864) = {"MTriggerInside", {}};

NFS_COPY_RDATA(0x008A3880)
const Rdata_008A3880 NFS_COPY_NAME(rdata_008A3880) = "MStateEnter";

NFS_COPY_RDATA(0x008A388C)
const Rdata_008A388C NFS_COPY_NAME(rdata_008A388C) = {"MStateExit", {}};

NFS_COPY_RDATA(0x008A3898)
const Rdata_008A3898 NFS_COPY_NAME(rdata_008A3898) = "MNotifyRaceTime";

NFS_COPY_RDATA(0x008A38A8)
const Rdata_008A38A8 NFS_COPY_NAME(rdata_008A38A8) = {
    "MNotifyRaceTimeSecTick", {}
};

NFS_COPY_RDATA(0x008A38C0)
const Rdata_008A38C0 NFS_COPY_NAME(rdata_008A38C0) = {
    "MNotifyRaceTimeExpired", {}
};

NFS_COPY_RDATA(0x008A38D8)
const Rdata_008A38D8 NFS_COPY_NAME(rdata_008A38D8) = {"MLoadingComplete", {}};

NFS_COPY_RDATA(0x008A393C)
const Rdata_008A393C NFS_COPY_NAME(rdata_008A393C) = {
    "MNotifyMilestoneProgress", {}
};

NFS_COPY_RDATA(0x008A3958)
const Rdata_008A3958 NFS_COPY_NAME(rdata_008A3958) = {"MEnteringGameplay", {}};

NFS_COPY_RDATA(0x008A396C)
const Rdata_008A396C NFS_COPY_NAME(rdata_008A396C) = {"MNotifyTimer", {}};

NFS_COPY_RDATA(0x008A3990)
const Rdata_008A3990 NFS_COPY_NAME(rdata_008A3990) = "MNotifyMilestoneReached";

NFS_COPY_RDATA(0x008A3D30)
const Rdata_008A3D30 NFS_COPY_NAME(rdata_008A3D30) = {"MNISComplete", {}};

NFS_COPY_RDATA(0x008A3D40)
const Rdata_008A3D40 NFS_COPY_NAME(rdata_008A3D40) = {"MNotifySpeedTrap", {}};

NFS_COPY_RDATA(0x008A3D54)
const Rdata_008A3D54 NFS_COPY_NAME(rdata_008A3D54) = {
    "MNotifyRacePlacement", {}
};

NFS_COPY_RDATA(0x008A3D6C)
const Rdata_008A3D6C NFS_COPY_NAME(rdata_008A3D6C) = {"MNotifyKnockedOut", {}};

NFS_COPY_RDATA(0x008A3D80)
const Rdata_008A3D80 NFS_COPY_NAME(rdata_008A3D80) = {
    "MNotifyChallengePassed", {}
};

NFS_COPY_RDATA(0x008A3D98)
const Rdata_008A3D98 NFS_COPY_NAME(rdata_008A3D98) = "MNotifyFinished";

NFS_COPY_RDATA(0x008A569C)
const Group_008A569C NFS_COPY_NAME(group_008A569C) = {
    {{0xbf50744eu, 0x42c80000u, 0x437f0000u, 0x42c80000u, 0x3f000000u}, {}},
    {"\\CSC_ADD", {}}
};
NFS_COPY_ALIAS(rdata_008A569C, group_008A569C, 0);
NFS_COPY_ALIAS(rdata_008A56B2, group_008A569C, 22);

NFS_COPY_RDATA(0x008A5AA8)
const Rdata_008A5AA8 NFS_COPY_NAME(rdata_008A5AA8) = {"ACTION_FLUSH", {}};

NFS_COPY_RDATA(0x008A5AB8)
const Rdata_008A5AB8 NFS_COPY_NAME(rdata_008A5AB8) = {"ACTION_UNPLUGGED", {}};

NFS_COPY_RDATA(0x008A5ACC)
const Rdata_008A5ACC NFS_COPY_NAME(rdata_008A5ACC) = {"ACTION_PLUGGED", {}};

NFS_COPY_RDATA(0x008A5ADC)
const Rdata_008A5ADC NFS_COPY_NAME(rdata_008A5ADC) = {
    "ACTION_EXITAPPLICATION", {}
};

NFS_COPY_RDATA(0x008A5AF4)
const Rdata_008A5AF4 NFS_COPY_NAME(rdata_008A5AF4) =
    "ICEACTION_SHUTTLE_SPEED_INC";

NFS_COPY_RDATA(0x008A5B10)
const Rdata_008A5B10 NFS_COPY_NAME(rdata_008A5B10) =
    "ICEACTION_SHUTTLE_SPEED_DEC";

NFS_COPY_RDATA(0x008A5B2C)
const Rdata_008A5B2C NFS_COPY_NAME(rdata_008A5B2C) = {
    "ICEACTION_SHUTTLE_DOWN", {}
};

NFS_COPY_RDATA(0x008A5B44)
const Rdata_008A5B44 NFS_COPY_NAME(rdata_008A5B44) = {
    "ICEACTION_SHUTTLE_UP", {}
};

NFS_COPY_RDATA(0x008A5B5C)
const Rdata_008A5B5C NFS_COPY_NAME(rdata_008A5B5C) = "ICEACTION_SHUTTLE_RIGHT";

NFS_COPY_RDATA(0x008A5B74)
const Rdata_008A5B74 NFS_COPY_NAME(rdata_008A5B74) = {
    "ICEACTION_SHUTTLE_LEFT", {}
};

NFS_COPY_RDATA(0x008A5B8C)
const Rdata_008A5B8C NFS_COPY_NAME(rdata_008A5B8C) = "ICEACTION_SHAKE_FRQ_INC";

NFS_COPY_RDATA(0x008A5BA4)
const Rdata_008A5BA4 NFS_COPY_NAME(rdata_008A5BA4) = "ICEACTION_SHAKE_FRQ_DEC";

NFS_COPY_RDATA(0x008A5BBC)
const Rdata_008A5BBC NFS_COPY_NAME(rdata_008A5BBC) = "ICEACTION_SHAKE_MAG_INC";

NFS_COPY_RDATA(0x008A5BD4)
const Rdata_008A5BD4 NFS_COPY_NAME(rdata_008A5BD4) = "ICEACTION_SHAKE_MAG_DEC";

NFS_COPY_RDATA(0x008A5BEC)
const Rdata_008A5BEC NFS_COPY_NAME(rdata_008A5BEC) = {
    "ICEACTION_BUBBLE_FORTH", {}
};

NFS_COPY_RDATA(0x008A5C04)
const Rdata_008A5C04 NFS_COPY_NAME(rdata_008A5C04) = {
    "ICEACTION_BUBBLE_BACK", {}
};

NFS_COPY_RDATA(0x008A5C1C)
const Rdata_008A5C1C NFS_COPY_NAME(rdata_008A5C1C) = {
    "ICEACTION_BUBBLE_RIGHT", {}
};

NFS_COPY_RDATA(0x008A5C34)
const Rdata_008A5C34 NFS_COPY_NAME(rdata_008A5C34) = {
    "ICEACTION_BUBBLE_LEFT", {}
};

NFS_COPY_RDATA(0x008A5C4C)
const Rdata_008A5C4C NFS_COPY_NAME(rdata_008A5C4C) =
    "ICEACTION_BUBBLE_SPIN_RIGHT";

NFS_COPY_RDATA(0x008A5C68)
const Rdata_008A5C68 NFS_COPY_NAME(rdata_008A5C68) = {
    "ICEACTION_BUBBLE_SPIN_LEFT", {}
};

NFS_COPY_RDATA(0x008A5C84)
const Rdata_008A5C84 NFS_COPY_NAME(rdata_008A5C84) = {
    "ICEACTION_BUBBLE_TILT_DOWN", {}
};

NFS_COPY_RDATA(0x008A5CA0)
const Rdata_008A5CA0 NFS_COPY_NAME(rdata_008A5CA0) = {
    "ICEACTION_BUBBLE_TILT_UP", {}
};

NFS_COPY_RDATA(0x008A5CBC)
const Rdata_008A5CBC NFS_COPY_NAME(rdata_008A5CBC) = {
    "ICEACTION_BUBBLE_DOWN", {}
};

NFS_COPY_RDATA(0x008A5CD4)
const Rdata_008A5CD4 NFS_COPY_NAME(rdata_008A5CD4) = "ICEACTION_BUBBLE_UP";

NFS_COPY_RDATA(0x008A5CE8)
const Rdata_008A5CE8 NFS_COPY_NAME(rdata_008A5CE8) = {
    "ICEACTION_BUBBLE_OUT", {}
};

NFS_COPY_RDATA(0x008A5D00)
const Rdata_008A5D00 NFS_COPY_NAME(rdata_008A5D00) = "ICEACTION_BUBBLE_IN";

NFS_COPY_RDATA(0x008A5D14)
const Rdata_008A5D14 NFS_COPY_NAME(rdata_008A5D14) = "ICEACTION_LETTERBOX_OUT";

NFS_COPY_RDATA(0x008A5D2C)
const Rdata_008A5D2C NFS_COPY_NAME(rdata_008A5D2C) = {
    "ICEACTION_LETTERBOX_IN", {}
};

NFS_COPY_RDATA(0x008A5D44)
const Rdata_008A5D44 NFS_COPY_NAME(rdata_008A5D44) = {"ICEACTION_ZOOM_OUT", {}};

NFS_COPY_RDATA(0x008A5D58)
const Rdata_008A5D58 NFS_COPY_NAME(rdata_008A5D58) = {"ICEACTION_ZOOM_IN", {}};

NFS_COPY_RDATA(0x008A5D6C)
const Rdata_008A5D6C NFS_COPY_NAME(rdata_008A5D6C) = {
    "ICEACTION_DUTCH_RIGHT", {}
};

NFS_COPY_RDATA(0x008A5D84)
const Rdata_008A5D84 NFS_COPY_NAME(rdata_008A5D84) = {
    "ICEACTION_DUTCH_LEFT", {}
};

NFS_COPY_RDATA(0x008A5D9C)
const Rdata_008A5D9C NFS_COPY_NAME(rdata_008A5D9C) = {
    "ICEACTION_SIMSPEED_DEC", {}
};

NFS_COPY_RDATA(0x008A5DB4)
const Rdata_008A5DB4 NFS_COPY_NAME(rdata_008A5DB4) = {
    "ICEACTION_SIMSPEED_INC", {}
};

NFS_COPY_RDATA(0x008A5DCC)
const Rdata_008A5DCC NFS_COPY_NAME(rdata_008A5DCC) = {"ICEACTION_CLIP_OUT", {}};

NFS_COPY_RDATA(0x008A5DE0)
const Rdata_008A5DE0 NFS_COPY_NAME(rdata_008A5DE0) = {"ICEACTION_CLIP_IN", {}};

NFS_COPY_RDATA(0x008A5DF4)
const Rdata_008A5DF4 NFS_COPY_NAME(rdata_008A5DF4) = "ICEACTION_ALT_1";

NFS_COPY_RDATA(0x008A5E04)
const Rdata_008A5E04 NFS_COPY_NAME(rdata_008A5E04) = {"ICEACTION_CANCEL", {}};

NFS_COPY_RDATA(0x008A5E18)
const Rdata_008A5E18 NFS_COPY_NAME(rdata_008A5E18) = {"ICEACTION_SELECT", {}};

NFS_COPY_RDATA(0x008A5E2C)
const Rdata_008A5E2C NFS_COPY_NAME(rdata_008A5E2C) = "ICEACTION_PASTE";

NFS_COPY_RDATA(0x008A5E3C)
const Rdata_008A5E3C NFS_COPY_NAME(rdata_008A5E3C) = {"ICEACTION_COPY", {}};

NFS_COPY_RDATA(0x008A5E4C)
const Rdata_008A5E4C NFS_COPY_NAME(rdata_008A5E4C) = {"ICEACTION_CUT", {}};

NFS_COPY_RDATA(0x008A5E5C)
const Rdata_008A5E5C NFS_COPY_NAME(rdata_008A5E5C) = {"ICEACTION_INSERT", {}};

NFS_COPY_RDATA(0x008A5E70)
const Rdata_008A5E70 NFS_COPY_NAME(rdata_008A5E70) =
    "ICEACTION_SCREENSHOT_STREAM";

NFS_COPY_RDATA(0x008A5E8C)
const Rdata_008A5E8C NFS_COPY_NAME(rdata_008A5E8C) = {
    "ICEACTION_SCREENSHOT", {}
};

NFS_COPY_RDATA(0x008A5EA4)
const Rdata_008A5EA4 NFS_COPY_NAME(rdata_008A5EA4) = {"ICEACTION_HIDE", {}};

NFS_COPY_RDATA(0x008A5EB4)
const Rdata_008A5EB4 NFS_COPY_NAME(rdata_008A5EB4) = {"ICEACTION_PLAY", {}};

NFS_COPY_RDATA(0x008A5EC4)
const Rdata_008A5EC4 NFS_COPY_NAME(rdata_008A5EC4) = {"ICEACTION_UNDO", {}};

NFS_COPY_RDATA(0x008A5ED4)
const Rdata_008A5ED4 NFS_COPY_NAME(rdata_008A5ED4) = {"ICEACTION_HELP", {}};

NFS_COPY_RDATA(0x008A5EE4)
const Rdata_008A5EE4 NFS_COPY_NAME(rdata_008A5EE4) = {"ICEACTION_DOWN", {}};

NFS_COPY_RDATA(0x008A5EF4)
const Rdata_008A5EF4 NFS_COPY_NAME(rdata_008A5EF4) = {"ICEACTION_UP", {}};

NFS_COPY_RDATA(0x008A5F04)
const Rdata_008A5F04 NFS_COPY_NAME(rdata_008A5F04) = {
    "ICEACTION_FAST_RIGHT", {}
};

NFS_COPY_RDATA(0x008A5F1C)
const Rdata_008A5F1C NFS_COPY_NAME(rdata_008A5F1C) = "ICEACTION_FAST_LEFT";

NFS_COPY_RDATA(0x008A5F30)
const Rdata_008A5F30 NFS_COPY_NAME(rdata_008A5F30) = "ICEACTION_RIGHT";

NFS_COPY_RDATA(0x008A5F40)
const Rdata_008A5F40 NFS_COPY_NAME(rdata_008A5F40) = {"ICEACTION_LEFT", {}};

NFS_COPY_RDATA(0x008A5F50)
const Rdata_008A5F50 NFS_COPY_NAME(rdata_008A5F50) = {
    "ICEACTION_GRAB_RIGHT", {}
};

NFS_COPY_RDATA(0x008A5F68)
const Rdata_008A5F68 NFS_COPY_NAME(rdata_008A5F68) = "ICEACTION_GRAB_LEFT";

NFS_COPY_RDATA(0x008A5F7C)
const Rdata_008A5F7C NFS_COPY_NAME(rdata_008A5F7C) = {
    "DEBUGACTION_TOGGLEDEMOCAMERAS", {}
};

NFS_COPY_RDATA(0x008A5F9C)
const Rdata_008A5F9C NFS_COPY_NAME(rdata_008A5F9C) =
    "DEBUGACTION_TOGGLECARCOLOUR";

NFS_COPY_RDATA(0x008A5FB8)
const Rdata_008A5FB8 NFS_COPY_NAME(rdata_008A5FB8) = {
    "DEBUGACTION_STOPRECORDPATH", {}
};

NFS_COPY_RDATA(0x008A5FD4)
const Rdata_008A5FD4 NFS_COPY_NAME(rdata_008A5FD4) = {
    "DEBUGACTION_SCREENSHOT", {}
};

NFS_COPY_RDATA(0x008A5FEC)
const Rdata_008A5FEC NFS_COPY_NAME(rdata_008A5FEC) = "DEBUGACTION_SIMSTEP";

NFS_COPY_RDATA(0x008A6000)
const Rdata_008A6000 NFS_COPY_NAME(rdata_008A6000) = {
    "DEBUGACTION_TOGGLESIMSTEP", {}
};

NFS_COPY_RDATA(0x008A601C)
const Rdata_008A601C NFS_COPY_NAME(rdata_008A601C) = {
    "DEBUGACTION_TOGGLEAI", {}
};

NFS_COPY_RDATA(0x008A6034)
const Rdata_008A6034 NFS_COPY_NAME(rdata_008A6034) = "DEBUGACTION_DROPCAR";

NFS_COPY_RDATA(0x008A6048)
const Rdata_008A6048 NFS_COPY_NAME(rdata_008A6048) = "DEBUGACTION_SUPER_TURBO";

NFS_COPY_RDATA(0x008A6060)
const Rdata_008A6060 NFS_COPY_NAME(rdata_008A6060) = {"DEBUGACTION_TURBO", {}};

NFS_COPY_RDATA(0x008A6074)
const Rdata_008A6074 NFS_COPY_NAME(rdata_008A6074) = {
    "DEBUGACTION_LOOK_D_RIGHT", {}
};

NFS_COPY_RDATA(0x008A6090)
const Rdata_008A6090 NFS_COPY_NAME(rdata_008A6090) = "DEBUGACTION_LOOK_D_LEFT";

NFS_COPY_RDATA(0x008A60A8)
const Rdata_008A60A8 NFS_COPY_NAME(rdata_008A60A8) = "DEBUGACTION_LOOK_D_DOWN";

NFS_COPY_RDATA(0x008A60C0)
const Rdata_008A60C0 NFS_COPY_NAME(rdata_008A60C0) = {
    "DEBUGACTION_LOOK_D_UP", {}
};

NFS_COPY_RDATA(0x008A60D8)
const Rdata_008A60D8 NFS_COPY_NAME(rdata_008A60D8) = {
    "DEBUGACTION_LOOK_RIGHT", {}
};

NFS_COPY_RDATA(0x008A60F0)
const Rdata_008A60F0 NFS_COPY_NAME(rdata_008A60F0) = {
    "DEBUGACTION_LOOK_LEFT", {}
};

NFS_COPY_RDATA(0x008A6108)
const Rdata_008A6108 NFS_COPY_NAME(rdata_008A6108) = {
    "DEBUGACTION_LOOK_DOWN", {}
};

NFS_COPY_RDATA(0x008A6120)
const Rdata_008A6120 NFS_COPY_NAME(rdata_008A6120) = "DEBUGACTION_LOOK_UP";

NFS_COPY_RDATA(0x008A6134)
const Rdata_008A6134 NFS_COPY_NAME(rdata_008A6134) = "DEBUGACTION_MOVE_D_BACK";

NFS_COPY_RDATA(0x008A614C)
const Rdata_008A614C NFS_COPY_NAME(rdata_008A614C) = {
    "DEBUGACTION_MOVE_D_FORWARD", {}
};

NFS_COPY_RDATA(0x008A6168)
const Rdata_008A6168 NFS_COPY_NAME(rdata_008A6168) = {
    "DEBUGACTION_MOVE_D_RIGHT", {}
};

NFS_COPY_RDATA(0x008A6184)
const Rdata_008A6184 NFS_COPY_NAME(rdata_008A6184) = "DEBUGACTION_MOVE_D_LEFT";

NFS_COPY_RDATA(0x008A619C)
const Rdata_008A619C NFS_COPY_NAME(rdata_008A619C) = {
    "DEBUGACTION_MOVE_BACK", {}
};

NFS_COPY_RDATA(0x008A61B4)
const Rdata_008A61B4 NFS_COPY_NAME(rdata_008A61B4) = {
    "DEBUGACTION_MOVE_FORWARD", {}
};

NFS_COPY_RDATA(0x008A61D0)
const Rdata_008A61D0 NFS_COPY_NAME(rdata_008A61D0) = {
    "DEBUGACTION_MOVE_RIGHT", {}
};

NFS_COPY_RDATA(0x008A61E8)
const Rdata_008A61E8 NFS_COPY_NAME(rdata_008A61E8) = {
    "DEBUGACTION_MOVE_LEFT", {}
};

NFS_COPY_RDATA(0x008A6200)
const Rdata_008A6200 NFS_COPY_NAME(rdata_008A6200) = {
    "DEBUGACTION_MOVE_DOWN", {}
};

NFS_COPY_RDATA(0x008A6218)
const Rdata_008A6218 NFS_COPY_NAME(rdata_008A6218) = "DEBUGACTION_MOVE_UP";

NFS_COPY_RDATA(0x008A622C)
const Rdata_008A622C NFS_COPY_NAME(rdata_008A622C) = {
    "VOIPACTION_PUSHTOTALK", {}
};

NFS_COPY_RDATA(0x008A62D8)
const Rdata_008A62D8 NFS_COPY_NAME(rdata_008A62D8) = "FRONTENDACTION_RTRIGGER";

NFS_COPY_RDATA(0x008A62F0)
const Rdata_008A62F0 NFS_COPY_NAME(rdata_008A62F0) = "FRONTENDACTION_LTRIGGER";

NFS_COPY_RDATA(0x008A6308)
const Rdata_008A6308 NFS_COPY_NAME(rdata_008A6308) = {
    "FRONTENDACTION_BUTTON5", {}
};

NFS_COPY_RDATA(0x008A6320)
const Rdata_008A6320 NFS_COPY_NAME(rdata_008A6320) = {
    "FRONTENDACTION_BUTTON4", {}
};

NFS_COPY_RDATA(0x008A6338)
const Rdata_008A6338 NFS_COPY_NAME(rdata_008A6338) = {
    "FRONTENDACTION_BUTTON3", {}
};

NFS_COPY_RDATA(0x008A6350)
const Rdata_008A6350 NFS_COPY_NAME(rdata_008A6350) = {
    "FRONTENDACTION_BUTTON2", {}
};

NFS_COPY_RDATA(0x008A6368)
const Rdata_008A6368 NFS_COPY_NAME(rdata_008A6368) = {
    "FRONTENDACTION_BUTTON1", {}
};

NFS_COPY_RDATA(0x008A6380)
const Rdata_008A6380 NFS_COPY_NAME(rdata_008A6380) = {
    "FRONTENDACTION_BUTTON0", {}
};

NFS_COPY_RDATA(0x008A6398)
const Rdata_008A6398 NFS_COPY_NAME(rdata_008A6398) = {
    "FRONTENDACTION_START", {}
};

NFS_COPY_RDATA(0x008A63B0)
const Rdata_008A63B0 NFS_COPY_NAME(rdata_008A63B0) = {
    "FRONTENDACTION_CANCEL_ALT", {}
};

NFS_COPY_RDATA(0x008A63CC)
const Rdata_008A63CC NFS_COPY_NAME(rdata_008A63CC) = {
    "FRONTENDACTION_CANCEL", {}
};

NFS_COPY_RDATA(0x008A63E4)
const Rdata_008A63E4 NFS_COPY_NAME(rdata_008A63E4) = {
    "FRONTENDACTION_ACCEPT", {}
};

NFS_COPY_RDATA(0x008A63FC)
const Rdata_008A63FC NFS_COPY_NAME(rdata_008A63FC) = {
    "FRONTENDACTION_RRIGHT", {}
};

NFS_COPY_RDATA(0x008A6414)
const Rdata_008A6414 NFS_COPY_NAME(rdata_008A6414) = {
    "FRONTENDACTION_RLEFT", {}
};

NFS_COPY_RDATA(0x008A642C)
const Rdata_008A642C NFS_COPY_NAME(rdata_008A642C) = {
    "FRONTENDACTION_RDOWN", {}
};

NFS_COPY_RDATA(0x008A6444)
const Rdata_008A6444 NFS_COPY_NAME(rdata_008A6444) = {"FRONTENDACTION_RUP", {}};

NFS_COPY_RDATA(0x008A6458)
const Rdata_008A6458 NFS_COPY_NAME(rdata_008A6458) = {
    "FRONTENDACTION_RIGHT", {}
};

NFS_COPY_RDATA(0x008A6470)
const Rdata_008A6470 NFS_COPY_NAME(rdata_008A6470) = "FRONTENDACTION_LEFT";

NFS_COPY_RDATA(0x008A6484)
const Rdata_008A6484 NFS_COPY_NAME(rdata_008A6484) = "FRONTENDACTION_DOWN";

NFS_COPY_RDATA(0x008A6498)
const Rdata_008A6498 NFS_COPY_NAME(rdata_008A6498) = {"FRONTENDACTION_UP", {}};

NFS_COPY_RDATA(0x008A64AC)
const Rdata_008A64AC NFS_COPY_NAME(rdata_008A64AC) = {
    "CAMERAACTION_PULLBACK", {}
};

NFS_COPY_RDATA(0x008A64C4)
const Rdata_008A64C4 NFS_COPY_NAME(rdata_008A64C4) = {
    "CAMERAACTION_LOOKBACK", {}
};

NFS_COPY_RDATA(0x008A64DC)
const Rdata_008A64DC NFS_COPY_NAME(rdata_008A64DC) = "CAMERAACTION_ENABLE_ICE";

NFS_COPY_RDATA(0x008A64F4)
const Rdata_008A64F4 NFS_COPY_NAME(rdata_008A64F4) = {"CAMERAACTION_DEBUG", {}};

NFS_COPY_RDATA(0x008A6508)
const Rdata_008A6508 NFS_COPY_NAME(rdata_008A6508) = "CAMERAACTION_CHANGE";

NFS_COPY_RDATA(0x008A651C)
const Rdata_008A651C NFS_COPY_NAME(rdata_008A651C) = {
    "GAMEACTION_DEBUGHUMAN4", {}
};

NFS_COPY_RDATA(0x008A6534)
const Rdata_008A6534 NFS_COPY_NAME(rdata_008A6534) = {
    "GAMEACTION_DEBUGHUMAN3", {}
};

NFS_COPY_RDATA(0x008A654C)
const Rdata_008A654C NFS_COPY_NAME(rdata_008A654C) = {
    "GAMEACTION_DEBUGHUMAN2", {}
};

NFS_COPY_RDATA(0x008A6564)
const Rdata_008A6564 NFS_COPY_NAME(rdata_008A6564) = {
    "GAMEACTION_DEBUGHUMAN1", {}
};

NFS_COPY_RDATA(0x008A657C)
const Rdata_008A657C NFS_COPY_NAME(rdata_008A657C) = "GAMEACTION_JUMP";

NFS_COPY_RDATA(0x008A658C)
const Rdata_008A658C NFS_COPY_NAME(rdata_008A658C) = "GAMEACTION_BACK";

NFS_COPY_RDATA(0x008A659C)
const Rdata_008A659C NFS_COPY_NAME(rdata_008A659C) = {"GAMEACTION_FORWARD", {}};

NFS_COPY_RDATA(0x008A65B0)
const Rdata_008A65B0 NFS_COPY_NAME(rdata_008A65B0) = {"GAMEACTION_RESET", {}};

NFS_COPY_RDATA(0x008A65C4)
const Rdata_008A65C4 NFS_COPY_NAME(rdata_008A65C4) = {"GAMEACTION_NOS", {}};

NFS_COPY_RDATA(0x008A65D4)
const Rdata_008A65D4 NFS_COPY_NAME(rdata_008A65D4) = {
    "GAMEACTION_SHIFTDOWN", {}
};

NFS_COPY_RDATA(0x008A65EC)
const Rdata_008A65EC NFS_COPY_NAME(rdata_008A65EC) = {"GAMEACTION_SHIFTUP", {}};

NFS_COPY_RDATA(0x008A6600)
const Rdata_008A6600 NFS_COPY_NAME(rdata_008A6600) = {
    "GAMEACTION_GAMEBREAKER", {}
};

NFS_COPY_RDATA(0x008A6618)
const Rdata_008A6618 NFS_COPY_NAME(rdata_008A6618) = {
    "GAMEACTION_HANDBRAKE", {}
};

NFS_COPY_RDATA(0x008A6630)
const Rdata_008A6630 NFS_COPY_NAME(rdata_008A6630) = {"GAMEACTION_BRAKE", {}};

NFS_COPY_RDATA(0x008A6644)
const Rdata_008A6644 NFS_COPY_NAME(rdata_008A6644) = {"GAMEACTION_GAS", {}};

NFS_COPY_RDATA(0x008A6654)
const Rdata_008A6654 NFS_COPY_NAME(rdata_008A6654) = {
    "GAMEACTION_TURNRIGHT", {}
};

NFS_COPY_RDATA(0x008A666C)
const Rdata_008A666C NFS_COPY_NAME(rdata_008A666C) = "GAMEACTION_TURNLEFT";

NFS_COPY_RDATA(0x008A6680)
const Rdata_008A6680 NFS_COPY_NAME(rdata_008A6680) = {
    "GAMEACTION_STEERRIGHT", {}
};

NFS_COPY_RDATA(0x008A6698)
const Rdata_008A6698 NFS_COPY_NAME(rdata_008A6698) = {
    "GAMEACTION_STEERLEFT", {}
};

NFS_COPY_RDATA(0x008A66B0)
const Rdata_008A66B0 NFS_COPY_NAME(rdata_008A66B0) = "NULL_ACTION";

NFS_COPY_RDATA(0x008A6708)
const Rdata_008A6708 NFS_COPY_NAME(rdata_008A6708) = {
    "E911Call", {}, {reinterpret_cast<NfsCodePtr>(&::nfs::message::E911CallEvent::RetireStorage), reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EAccelerate)}
};

NFS_COPY_RDATA(0x008A684C)
const Rdata_008A684C NFS_COPY_NAME(rdata_008A684C) = {
    "EBailPursuit", {}, {&nfs_code_6568560, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EBecomeAiCar)}
};

NFS_COPY_RDATA(0x008A6930)
const Rdata_008A6930 NFS_COPY_NAME(rdata_008A6930) = {
    "SmackableParams", {&nfs_code_6468544, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EChangeState)}
};

NFS_COPY_RDATA(0x008A69AC)
const Rdata_008A69AC NFS_COPY_NAME(rdata_008A69AC) = {
    "ECommitRenderAssets", {&nfs_code_6555136, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EDamageLights)}
};

NFS_COPY_RDATA(0x008A69C8)
const Rdata_008A69C8 NFS_COPY_NAME(rdata_008A69C8) = {
    "EDamageLights", {}, {&nfs_code_6469248, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EDDaySpeech)}
};

NFS_COPY_RDATA(0x008A6A14)
const Rdata_008A6A14 NFS_COPY_NAME(rdata_008A6A14) = {
    "EDeliverMessage", {&nfs_code_6555184, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EDestroyVehicle)}
};

NFS_COPY_RDATA(0x008A6A2C)
const Rdata_008A6A2C NFS_COPY_NAME(rdata_008A6A2C) = {
    "EDestroyVehicle", {&nfs_code_6555232, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EDisablePursuitVehicle)}
};

NFS_COPY_RDATA(0x008A6A44)
const Rdata_008A6A44 NFS_COPY_NAME(rdata_008A6A44) = {
    "EDisablePursuitVehicle", {}, {&nfs_code_6470688, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EDisableTrigger)}
};

NFS_COPY_RDATA(0x008A6A64)
const Rdata_008A6A64 NFS_COPY_NAME(rdata_008A6A64) = {
    "EDisableTrigger", {&nfs_code_6470864, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EDispIntroRace)}
};

NFS_COPY_RDATA(0x008A6A94)
const Rdata_008A6A94 NFS_COPY_NAME(rdata_008A6A94) = {
    "EDynamicRegion", {}, {&nfs_code_6555280, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EEnableAIPhysics)}
};

NFS_COPY_RDATA(0x008A6AAC)
const Rdata_008A6AAC NFS_COPY_NAME(rdata_008A6AAC) = {
    "EEnableAIPhysics", {}, {&nfs_code_6471504, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EEnableCollisionElement)}
};

NFS_COPY_RDATA(0x008A6AC8)
const Rdata_008A6AC8 NFS_COPY_NAME(rdata_008A6AC8) = {
    "EEnableCollisionElement", {&nfs_code_6555328, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EEnableModeling)}
};

NFS_COPY_RDATA(0x008A6B00)
const Rdata_008A6B00 NFS_COPY_NAME(rdata_008A6B00) = {
    "EEnableTrigger", {}, {&nfs_code_6555376, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EEndCarStop)}
};

NFS_COPY_RDATA(0x008A6B24)
const Rdata_008A6B24 NFS_COPY_NAME(rdata_008A6B24) = {"MNotifyEngineBlown", {}};

NFS_COPY_RDATA(0x008A6B38)
const Rdata_008A6B38 NFS_COPY_NAME(rdata_008A6B38) = {
    "MEnterRaceOverFlow", {}, {&nfs_code_6555552, reinterpret_cast<NfsCodePtr>(&::nfs::message::EngineBlownEvent::Name)}
};

NFS_COPY_RDATA(0x008A6B98)
const Rdata_008A6B98 NFS_COPY_NAME(rdata_008A6B98) = {
    "EExitEngagableTrigger", {}, {&nfs_code_6473296, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EFadeScreenNoLoadingBarOff)}
};

NFS_COPY_RDATA(0x008A6BB8)
const Rdata_008A6BB8 NFS_COPY_NAME(rdata_008A6BB8) = {
    "EFadeScreenNoLoadingBarOff", {}, {&nfs_code_6473520, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EFadeScreenNoLoadingBarOn)}
};

NFS_COPY_RDATA(0x008A6C4C)
const Rdata_008A6C4C NFS_COPY_NAME(rdata_008A6C4C) = {"EFadeScreenOn", {}};

NFS_COPY_RDATA(0x008A6C5C)
const Rdata_008A6C5C NFS_COPY_NAME(rdata_008A6C5C) = {
    "EFireEventList", {}, {&nfs_code_6474592, &nfs_code_6431072}
};

NFS_COPY_RDATA(0x008A6C74)
const Rdata_008A6C74 NFS_COPY_NAME(rdata_008A6C74) = {
    "EFireRandomTrigger", {}, {&nfs_code_6555968, &nfs_code_6431296}
};

NFS_COPY_RDATA(0x008A6C90)
const Rdata_008A6C90 NFS_COPY_NAME(rdata_008A6C90) = {
    "EFireTriggerSpeedCondition", {}, {&nfs_code_6556016, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EForceCarStop)}
};

NFS_COPY_RDATA(0x008A6D0C)
const Rdata_008A6D0C NFS_COPY_NAME(rdata_008A6D0C) = {
    "EHideObject", {&nfs_code_6556336, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EHidePart)}
};

NFS_COPY_RDATA(0x008A6D78)
const Rdata_008A6D78 NFS_COPY_NAME(rdata_008A6D78) = {
    "EJointDetached", {}, {&nfs_code_6524000, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EJumpToStrategyFlow)}
};

NFS_COPY_RDATA(0x008A6E64)
const Rdata_008A6E64 NFS_COPY_NAME(rdata_008A6E64) = {
    "EMomentStrm", {&nfs_code_6478368, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::ENISAeroDynamics)}
};

NFS_COPY_RDATA(0x008A6EE8)
const Rdata_008A6EE8 NFS_COPY_NAME(rdata_008A6EE8) = {
    "ENISConstraint", {}, {&nfs_code_6478576, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::ENISCopCarDoors)}
};

NFS_COPY_RDATA(0x008A6F00)
const Rdata_008A6F00 NFS_COPY_NAME(rdata_008A6F00) = {
    "ENISCopCarDoors", {&nfs_code_6478912, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::ENISCopLights)}
};

NFS_COPY_RDATA(0x008A6FCC)
const Rdata_008A6FCC NFS_COPY_NAME(rdata_008A6FCC) = {
    "ENISNukeSmack", {}, {&nfs_code_6481088, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::ENISOverlayMessage)}
};

NFS_COPY_RDATA(0x008A6FE4)
const Rdata_008A6FE4 NFS_COPY_NAME(rdata_008A6FE4) = {
    "ENISOverlayMessage", {}, {&nfs_code_6481376, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::ENISPixelate)}
};

NFS_COPY_RDATA(0x008A70B4)
const Rdata_008A70B4 NFS_COPY_NAME(rdata_008A70B4) = {
    "ENISTimeOfDay", {}, {&nfs_code_6483328, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::ENISVisualLook)}
};

NFS_COPY_RDATA(0x008A71D4)
const Rdata_008A71D4 NFS_COPY_NAME(rdata_008A71D4) = {
    "EPlayRaceNIS", {}, {&nfs_code_6532352, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EProcessAreaStimulus)}
};

NFS_COPY_RDATA(0x008A7270)
const Rdata_008A7270 NFS_COPY_NAME(rdata_008A7270) = {
    "ERaceSheetOn", {}, {&nfs_code_6559760, &nfs_code_6440032}
};

NFS_COPY_RDATA(0x008A729C)
const Rdata_008A729C NFS_COPY_NAME(rdata_008A729C) = {
    "ExplosionParams", {&nfs_code_6488336, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::ERandomExplosion)}
};

NFS_COPY_RDATA(0x008A72B4)
const Rdata_008A72B4 NFS_COPY_NAME(rdata_008A72B4) = {
    "ERandomExplosion", {}, {&nfs_code_6488576, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EReloadGame)}
};

NFS_COPY_RDATA(0x008A7334)
const Rdata_008A7334 NFS_COPY_NAME(rdata_008A7334) = {
    "ERequestEventInfoDialog", {&nfs_code_6569520, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EResetPlayerCar)}
};

NFS_COPY_RDATA(0x008A7354)
const Rdata_008A7354 NFS_COPY_NAME(rdata_008A7354) = {
    "EResetPlayerCar", {&nfs_code_6489472, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EResetProps)}
};

NFS_COPY_RDATA(0x008A73A8)
const Rdata_008A73A8 NFS_COPY_NAME(rdata_008A73A8) = {"MRestartRace", {}};

NFS_COPY_RDATA(0x008A73D0)
const Rdata_008A73D0 NFS_COPY_NAME(rdata_008A73D0) = {
    "EScheduleEvent", {}, {&nfs_code_6572048, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EScheduleEventUpdate)}
};

NFS_COPY_RDATA(0x008A7418)
const Rdata_008A7418 NFS_COPY_NAME(rdata_008A7418) = {
    "ESetCopAutoSpawnMode", {}, {&nfs_code_6569808, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::ESetPlayerCarReset)}
};

NFS_COPY_RDATA(0x008A7438)
const Rdata_008A7438 NFS_COPY_NAME(rdata_008A7438) = {
    "ESetPlayerCarReset", {}, {&nfs_code_6491328, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::ESetPlayerCollisionCache)}
};

NFS_COPY_RDATA(0x008A7454)
const Rdata_008A7454 NFS_COPY_NAME(rdata_008A7454) = {
    "ESetPlayerCollisionCache", {}, {&nfs_code_6491488, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::ESetSimRate)}
};

NFS_COPY_RDATA(0x008A74E8)
const Rdata_008A74E8 NFS_COPY_NAME(rdata_008A74E8) = {
    "EShowMilestones", {&nfs_code_6533264, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EShowRaceCountdown)}
};

NFS_COPY_RDATA(0x008A7534)
const Rdata_008A7534 NFS_COPY_NAME(rdata_008A7534) = {"MEnterFreeRoam", {}};

NFS_COPY_RDATA(0x008A763C)
const Rdata_008A763C NFS_COPY_NAME(rdata_008A763C) = {
    "ETerminateMusic", {&nfs_code_6496032, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::ETips)}
};

NFS_COPY_RDATA(0x008A7690)
const Rdata_008A7690 NFS_COPY_NAME(rdata_008A7690) = {
    "ETriggerMomentNIS", {}, {&nfs_code_6569856, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::ETuneVehicle)}
};

NFS_COPY_RDATA(0x008A76AC)
const Rdata_008A76AC NFS_COPY_NAME(rdata_008A76AC) = {
    "ETuneVehicle", {}, {&nfs_code_6496608, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EUnPause)}
};

NFS_COPY_RDATA(0x008A7720)
const Rdata_008A7720 NFS_COPY_NAME(rdata_008A7720) = {
    "EWorldMapOff", {}, {&nfs_code_6497088, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EWorldMapOn)}
};

NFS_COPY_RDATA(0x008A7770)
const Rdata_008A7770 NFS_COPY_NAME(rdata_008A7770) = {
    "MEnterPostRaceFlow", 0x00
};

NFS_COPY_RDATA(0x008A7784)
const Rdata_008A7784 NFS_COPY_NAME(rdata_008A7784) = {"ZoneType", {}, 0x00};

NFS_COPY_RDATA(0x008A77B0)
const Rdata_008A77B0 NFS_COPY_NAME(rdata_008A77B0) = "NISName";

NFS_COPY_RDATA(0x008A77B8)
const Rdata_008A77B8 NFS_COPY_NAME(rdata_008A77B8) = "MNotifyCellCallComplete";

NFS_COPY_RDATA(0x008A77D0)
const Rdata_008A77D0 NFS_COPY_NAME(rdata_008A77D0) = {
    "MNotifyCellCallStarted", 0x00
};

NFS_COPY_RDATA(0x008A77E8)
const Rdata_008A77E8 NFS_COPY_NAME(rdata_008A77E8) = {
    "ChallengeName", {}, 0x00
};

NFS_COPY_RDATA(0x008A7820)
const Rdata_008A7820 NFS_COPY_NAME(rdata_008A7820) = {
    "MNotifyOnlineRaceOver", {}, 0x00
};

NFS_COPY_RDATA(0x008A7874)
const Rdata_008A7874 NFS_COPY_NAME(rdata_008A7874) = {"MNotifySimTick", 0x00};

NFS_COPY_RDATA(0x008A7898)
const Rdata_008A7898 NFS_COPY_NAME(rdata_008A7898) = "MNotifySpeechStatus";

NFS_COPY_RDATA(0x008A78CC)
const Rdata_008A78CC NFS_COPY_NAME(rdata_008A78CC) = {"Name", {}};

NFS_COPY_RDATA(0x008A78D4)
const Rdata_008A78D4 NFS_COPY_NAME(rdata_008A78D4) = "MPlayerEnterPursuit";

NFS_COPY_RDATA(0x008A78F8)
const Rdata_008A78F8 NFS_COPY_NAME(rdata_008A78F8) = {"MPursuitOver", {}};

NFS_COPY_RDATA(0x008A7908)
const Rdata_008A7908 NFS_COPY_NAME(rdata_008A7908) = "MQuitToFrontEnd";

NFS_COPY_RDATA(0x008A7938)
const Rdata_008A7938 NFS_COPY_NAME(rdata_008A7938) = {"MSpawnCop", {}, 0x00};

NFS_COPY_RDATA(0x008A7974)
const Rdata_008A7974 NFS_COPY_NAME(rdata_008A7974) = {"MSpawnTraffic", {}};

NFS_COPY_RDATA(0x008A79F4)
const Rdata_008A79F4 NFS_COPY_NAME(rdata_008A79F4) = {
    "ACTIONQUEUE: %3d  Port %d, id =%2d  %s", {}
};

NFS_COPY_RDATA(0x008A7A1C)
const Rdata_008A7A1C NFS_COPY_NAME(rdata_008A7A1C) = {
    &nfs_code_6453456, &nfs_code_8147456, &nfs_code_8147456, &nfs_code_8147456,
    &nfs_code_8147456, &nfs_code_6505200, &nfs_code_6566096, &nfs_code_6458640,
    &nfs_code_6458896, &nfs_code_6458928
};

NFS_COPY_CODE(6430480);
NFS_COPY_CODE(6523328);
NFS_COPY_CODE(6525024);
NFS_COPY_CODE(6525488);
NFS_COPY_CODE(6525920);
NFS_COPY_CODE(6526336);
NFS_COPY_CODE(6526816);
NFS_COPY_CODE(6527312);
NFS_COPY_CODE(6527824);
NFS_COPY_CODE(6528496);
NFS_COPY_CODE(6529024);
NFS_COPY_CODE(6529536);
NFS_COPY_CODE(6530208);
NFS_COPY_CODE(6532608);
NFS_COPY_CODE(6555920);

static_assert(sizeof(Rdata_008A7C20) == 0x70);
NFS_COPY_RDATA(0x008A7C20)
const Rdata_008A7C20 NFS_COPY_NAME(rdata_008A7C20) = {
    &nfs_code_6555920, &nfs_code_6430480, &nfs_code_6523328, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EGTriggerInternal),
    &nfs_code_6525024, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::ENISBrakelock), &nfs_code_6525488, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::ENISBurnout),
    &nfs_code_6525920, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::ENISCarDamageReset), &nfs_code_6526336, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::ENISCarPitch),
    &nfs_code_6526816, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::ENISCarRoll), &nfs_code_6527312, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::ENISCarShake),
    &nfs_code_6527824, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::ENISConstraint), &nfs_code_6528496, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::ENISLights),
    &nfs_code_6529024, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::ENISNeutralRev), &nfs_code_6529536, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::ENISNitro),
    &nfs_code_6530208, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::ENISSteering), &nfs_code_6532608, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EQuitDemo)
};

NFS_COPY_RDATA(0x008A7E78)
const Rdata_008A7E78 NFS_COPY_NAME(rdata_008A7E78) = "Unnamed";

NFS_COPY_RDATA(0x008A9418)
const Rdata_008A9418 NFS_COPY_NAME(rdata_008A9418) = {"AIParams", {}};

NFS_COPY_RDATA(0x008A9424)
const Rdata_008A9424 NFS_COPY_NAME(rdata_008A9424) = "RBComplexParams";

NFS_COPY_RDATA(0x008A9434)
const Rdata_008A9434 NFS_COPY_NAME(rdata_008A9434) = {"RBSimpleParams", {}};

NFS_COPY_RDATA(0x008A9444)
const Rdata_008A9444 NFS_COPY_NAME(rdata_008A9444) = {"SuspensionParams", {}};

NFS_COPY_RDATA(0x008A9458)
const Rdata_008A9458 NFS_COPY_NAME(rdata_008A9458) = {"EngineParams", {}};

NFS_COPY_RDATA(0x008A9468)
const Rdata_008A9468 NFS_COPY_NAME(rdata_008A9468) = {"DamageParams", {}};

NFS_COPY_CODE(8875040);
NFS_COPY_CODE(8876096);
NFS_COPY_CODE(8875072);
NFS_COPY_CODE(8875092);


NFS_COPY_RDATA(0x008D99FC)
const Group_008D99FC NFS_COPY_NAME(group_008D99FC) = {
    -1, &nfs_code_8875040, 0x19930520u, 1u, &group_008D99FC,
    0u, nullptr, 0u, nullptr,
    -1,
    &nfs_code_8875072,
    -1,
    &nfs_code_8875092,
    0x19930520u,
    2u,
    reinterpret_cast<const unsigned char*>(&group_008D99FC) + 0x24u,
    0u,
    nullptr,
    0u,
    nullptr,
};
NFS_COPY_ALIAS(rdata_008D9A30, group_008D99FC, 0x34);


NFS_COPY_CODE(8875776);
NFS_COPY_CODE(8875796);
NFS_COPY_CODE(8875816);
NFS_COPY_CODE(8875836);
NFS_COPY_CODE(8876160);
NFS_COPY_CODE(8876180);
NFS_COPY_CODE(8876608);
NFS_COPY_CODE(8876628);
NFS_COPY_CODE(8876648);
NFS_COPY_CODE(8876668);
NFS_COPY_CODE(8876688);

NFS_COPY_CODE(8875616);
NFS_COPY_CODE(8875648);

// Restore 12 physical bytes after the removed run at 0x008DA0BC (108 original bytes).
using Group_008D9C20WithTail = RdataWithRemovedTail<Group_008D9C20, 12>;
static_assert(sizeof(Group_008D9C20WithTail) == sizeof(Group_008D9C20) + 12);

extern const Group_008D9C20 NFS_COPY_NAME(group_008D9C20);
NFS_COPY_RDATA(0x008D9C20)
const Group_008D9C20WithTail NFS_COPY_NAME(group_008D9C20_with_tail) = {{
    {},
    {},
    -1, &nfs_code_8875616, 0x19930520u, 1u,
    reinterpret_cast<const unsigned char*>(&group_008D9C20) + 0x48u,
    0u, nullptr, 0u, nullptr,
    -1, &nfs_code_8875648, 0x19930520u, 1u,
    reinterpret_cast<const unsigned char*>(&group_008D9C20) + 0x6cu,
    0u, nullptr, 0u, nullptr,
    {},
    {},
    {},
    -1,
    &nfs_code_8875776,
    -1,
    &nfs_code_8875796,
    -1,
    &nfs_code_8875816,
    -1,
    &nfs_code_8875836,
    0x19930520u,
    4u,
    reinterpret_cast<const unsigned char*>(&group_008D9C20) + 0xfcu,
    0u,
    nullptr,
    0u,
    nullptr,
    {},
    {},
    {},
    {},
    {},
    {},
    -1, &nfs_code_8876096, 0x19930520u, 1u,
    reinterpret_cast<const unsigned char*>(&group_008D9C20) + 0x234u,
    0u, nullptr, 0u, nullptr,
    {},
    -1,
    &nfs_code_8876160,
    -1,
    &nfs_code_8876180,
    0x19930520u,
    2u,
    reinterpret_cast<const unsigned char*>(&group_008D9C20) + 0x27cu,
    0u,
    nullptr,
    0u,
    nullptr,
    {},
    {},
    {},
    {},
    {},
    {},
    {},
    {},
    {},
    -1,
    &nfs_code_8876608,
    -1,
    &nfs_code_8876628,
    -1,
    &nfs_code_8876648,
    -1,
    &nfs_code_8876668,
    -1,
    &nfs_code_8876688,
    0x19930520u,
    5u,
    reinterpret_cast<const unsigned char*>(&group_008D9C20) + 0x458u,
    0u,
    nullptr,
    0u,
    nullptr
}, {}};
NFS_COPY_ALIAS(group_008D9C20, group_008D9C20_with_tail, 0);
NFS_COPY_ALIAS(rdata_008D9D1C, group_008D9C20, 0xfc);
NFS_COPY_ALIAS(rdata_008D9D3C, group_008D9C20, 0x11c);
NFS_COPY_ALIAS(rdata_008DA0A0, group_008D9C20, 0x480);
NFS_COPY_ALIAS(rdata_008D9E9C, group_008D9C20, 0x27c);
NFS_COPY_ALIAS(rdata_008D9EAC, group_008D9C20, 0x28c);


NFS_COPY_RDATA(0x008DA170)
const Group_008DA170 NFS_COPY_NAME(group_008DA170) = {{}};



















NFS_COPY_ALIAS(rdata_008D9C20, group_008D9C20, 0x0);
NFS_COPY_ALIAS(rdata_008D9C28, group_008D9C20, 0x8);
NFS_COPY_ALIAS(rdata_008D9C44, group_008D9C20, 0x24);
NFS_COPY_ALIAS(rdata_008D9C4C, group_008D9C20, 0x2c);
NFS_COPY_ALIAS(rdata_008D9C70, group_008D9C20, 0x50);
NFS_COPY_ALIAS(rdata_008D9C94, group_008D9C20, 0x74);
NFS_COPY_ALIAS(rdata_008D9CD4, group_008D9C20, 0xb4);
NFS_COPY_ALIAS(rdata_008D9CDC, group_008D9C20, 0xbc);
NFS_COPY_ALIAS(rdata_008D9D58, group_008D9C20, 0x138);
NFS_COPY_ALIAS(rdata_008D9D60, group_008D9C20, 0x140);
NFS_COPY_ALIAS(rdata_008D9D7C, group_008D9C20, 0x15c);
NFS_COPY_ALIAS(rdata_008D9D84, group_008D9C20, 0x164);
NFS_COPY_ALIAS(rdata_008D9DE8, group_008D9C20, 0x1c8);
NFS_COPY_ALIAS(rdata_008D9DF0, group_008D9C20, 0x1d0);
NFS_COPY_ALIAS(rdata_008D9E30, group_008D9C20, 0x210);
NFS_COPY_ALIAS(rdata_008D9E38, group_008D9C20, 0x218);
NFS_COPY_ALIAS(rdata_008D9EEC, group_008D9C20, 0x2cc);
NFS_COPY_ALIAS(rdata_008D9EF4, group_008D9C20, 0x2d4);
NFS_COPY_ALIAS(rdata_008D9FA0, group_008D9C20, 0x380);
NFS_COPY_ALIAS(rdata_008D9FA8, group_008D9C20, 0x388);
NFS_COPY_ALIAS(rdata_008D9FE8, group_008D9C20, 0x3c8);
NFS_COPY_ALIAS(rdata_008D9FF0, group_008D9C20, 0x3d0);
NFS_COPY_ALIAS(rdata_008DA00C, group_008D9C20, 0x3ec);
NFS_COPY_ALIAS(rdata_008DA014, group_008D9C20, 0x3f4);
NFS_COPY_ALIAS(rdata_008DA030, group_008D9C20, 0x410);
NFS_COPY_ALIAS(rdata_008DA038, group_008D9C20, 0x418);
NFS_COPY_ALIAS(rdata_008DA054, group_008D9C20, 0x434);
NFS_COPY_ALIAS(rdata_008DA05C, group_008D9C20, 0x43c);
NFS_COPY_ALIAS(rdata_008D99FC, group_008D99FC, 0x0);
NFS_COPY_ALIAS(rdata_008D9A04, group_008D99FC, 0x8);
NFS_COPY_ALIAS(rdata_008D9E54, group_008D9C20, 0x234);
NFS_COPY_ALIAS(rdata_008D9E5C, group_008D9C20, 0x23c);
NFS_COPY_CODE(4425966); // 0x004388EE: saved fresh-block catch and rethrow.
NFS_COPY_REF(rdata_008CA8F0);
NFS_COPY_RDATA(0x008CA8F0)
const Rdata_008CA8F0 NFS_COPY_NAME(rdata_008CA8F0) = {
    {{-1, nullptr}, {-1, nullptr}},
    0, nullptr, 0, nfs_code_4425966,
    0, 0, 1, 1, rdata_008CA8F0_ref + 16,
    0x19930520u, 2, rdata_008CA8F0_ref, 1, rdata_008CA8F0_ref + 32,
    0, nullptr
};
NFS_COPY_ALIAS(rdata_008CA900, rdata_008CA8F0, 16);
NFS_COPY_ALIAS(rdata_008CA910, rdata_008CA8F0, 32);
NFS_COPY_ALIAS(rdata_008CA924, rdata_008CA8F0, 52);

NFS_COPY_CODE(4426808); // 0x00438C38: saved fresh-block catch and rethrow.
NFS_COPY_REF(rdata_008CA9E0);
NFS_COPY_RDATA(0x008CA9E0)
const Rdata_008CA9E0 NFS_COPY_NAME(rdata_008CA9E0) = {
    {{-1, nullptr}, {-1, nullptr}},
    0, nullptr, 0, nfs_code_4426808,
    0, 0, 1, 1, rdata_008CA9E0_ref + 16,
    0x19930520u, 2, rdata_008CA9E0_ref, 1, rdata_008CA9E0_ref + 32,
    0, nullptr
};
NFS_COPY_ALIAS(rdata_008CA9F0, rdata_008CA9E0, 16);
NFS_COPY_ALIAS(rdata_008CAA00, rdata_008CA9E0, 32);
NFS_COPY_ALIAS(rdata_008CAA14, rdata_008CA9E0, 52);

NFS_COPY_CODE(4427129); // 0x00438D79: saved fresh-block catch and rethrow.
NFS_COPY_REF(rdata_008CAA30);
NFS_COPY_RDATA(0x008CAA30)
const Rdata_008CAA30 NFS_COPY_NAME(rdata_008CAA30) = {
    {{-1, nullptr}, {-1, nullptr}},
    0, nullptr, 0, nfs_code_4427129,
    0, 0, 1, 1, rdata_008CAA30_ref + 16,
    0x19930520u, 2, rdata_008CAA30_ref, 1, rdata_008CAA30_ref + 32,
    0, nullptr
};
NFS_COPY_ALIAS(rdata_008CAA40, rdata_008CAA30, 16);
NFS_COPY_ALIAS(rdata_008CAA50, rdata_008CAA30, 32);
NFS_COPY_ALIAS(rdata_008CAA64, rdata_008CAA30, 52);

NFS_COPY_CODE(4427960); // 0x004390B8: saved fresh-block catch and rethrow.
NFS_COPY_REF(rdata_008CAB20);
// Restore 8 physical bytes after the removed run at 0x008CAB70 (216 original bytes).
using Group_008CAB20WithTail = RdataWithRemovedTail<Rdata_008CAB20, 8>;
static_assert(sizeof(Group_008CAB20WithTail) == sizeof(Rdata_008CAB20) + 8);
static_assert(offsetof(Group_008CAB20WithTail, payload) == 0);

NFS_COPY_RDATA(0x008CAB20)
const Group_008CAB20WithTail NFS_COPY_NAME(group_008CAB20_with_tail) = {{
    {{-1, nullptr}, {-1, nullptr}},
    0, nullptr, 0, nfs_code_4427960,
    0, 0, 1, 1, rdata_008CAB20_ref + 16,
    0x19930520u, 2, rdata_008CAB20_ref, 1, rdata_008CAB20_ref + 32,
    0, nullptr
}, {}};
NFS_COPY_ALIAS(rdata_008CAB20, group_008CAB20_with_tail, 0);
NFS_COPY_ALIAS(rdata_008CAB30, rdata_008CAB20, 16);
NFS_COPY_ALIAS(rdata_008CAB40, rdata_008CAB20, 32);
NFS_COPY_ALIAS(rdata_008CAB54, rdata_008CAB20, 52);

NFS_COPY_CODE(5943633); // 0x005AB151: saved fresh-block catch and rethrow.
NFS_COPY_REF(rdata_008D5E58);
// Restore 8 physical bytes after the removed run at 0x008D5EA8 (3164 original bytes).
using Group_008D5E58WithTail = RdataWithRemovedTail<Rdata_008D5E58, 8>;
static_assert(sizeof(Group_008D5E58WithTail) == sizeof(Rdata_008D5E58) + 8);

NFS_COPY_RDATA(0x008D5E58)
const Group_008D5E58WithTail NFS_COPY_NAME(group_008D5E58_with_tail) = {{
    {{-1, nullptr}, {-1, nullptr}},
    0, nullptr, 0, nfs_code_5943633,
    0, 0, 1, 1, rdata_008D5E58_ref + 16,
    0x19930520u, 2, rdata_008D5E58_ref, 1, rdata_008D5E58_ref + 32,
    0, nullptr
}, {}};
NFS_COPY_ALIAS(rdata_008D5E58, group_008D5E58_with_tail, 0);
NFS_COPY_ALIAS(rdata_008D5E68, rdata_008D5E58, 16);
NFS_COPY_ALIAS(rdata_008D5E78, rdata_008D5E58, 32);
NFS_COPY_ALIAS(rdata_008D5E8C, rdata_008D5E58, 52);

NFS_COPY_REF(rdata_008D6E94);
NFS_COPY_RDATA(0x008D6E94)
const Rdata_008D6E94 NFS_COPY_NAME(rdata_008D6E94) = {
    {{-1, nullptr}, {-1, nullptr}},
    0, nullptr, 0, nullptr,
    0, 0, 1, 1, rdata_008D6E94_ref + 16,
    0x19930520u, 2, rdata_008D6E94_ref, 1, rdata_008D6E94_ref + 32,
    0, nullptr
};
NFS_COPY_ALIAS(rdata_008D6EA4, rdata_008D6E94, 16);
NFS_COPY_ALIAS(rdata_008D6EB4, rdata_008D6E94, 32);
NFS_COPY_ALIAS(rdata_008D6EC8, rdata_008D6E94, 52);

NFS_COPY_CODE(6124342); // 0x005D7336: saved fresh-block catch and rethrow.
NFS_COPY_REF(rdata_008D6EE4);
NFS_COPY_RDATA(0x008D6EE4)
const Rdata_008D6EE4 NFS_COPY_NAME(rdata_008D6EE4) = {
    {{-1, nullptr}, {-1, nullptr}},
    0, nullptr, 0, nfs_code_6124342,
    0, 0, 1, 1, rdata_008D6EE4_ref + 16,
    0x19930520u, 2, rdata_008D6EE4_ref, 1, rdata_008D6EE4_ref + 32,
    0, nullptr
};
NFS_COPY_ALIAS(rdata_008D6EF4, rdata_008D6EE4, 16);
NFS_COPY_ALIAS(rdata_008D6F04, rdata_008D6EE4, 32);
NFS_COPY_ALIAS(rdata_008D6F18, rdata_008D6EE4, 52);

NFS_COPY_CODE(6124623); // 0x005D744F: saved fresh-block catch and rethrow.
NFS_COPY_REF(rdata_008D6F34);
// Restore 8 physical bytes after the removed run at 0x008D6F84 (72 original bytes).
using Group_008D6F34WithTail = RdataWithRemovedTail<Rdata_008D6F34, 8>;
static_assert(sizeof(Group_008D6F34WithTail) == sizeof(Rdata_008D6F34) + 8);

NFS_COPY_RDATA(0x008D6F34)
const Group_008D6F34WithTail NFS_COPY_NAME(group_008D6F34_with_tail) = {{
    {{-1, nullptr}, {-1, nullptr}},
    0, nullptr, 0, nfs_code_6124623,
    0, 0, 1, 1, rdata_008D6F34_ref + 16,
    0x19930520u, 2, rdata_008D6F34_ref, 1, rdata_008D6F34_ref + 32,
    0, nullptr
}, {}};
NFS_COPY_ALIAS(rdata_008D6F34, group_008D6F34_with_tail, 0);
NFS_COPY_ALIAS(rdata_008D6F44, rdata_008D6F34, 16);
NFS_COPY_ALIAS(rdata_008D6F54, rdata_008D6F34, 32);
NFS_COPY_ALIAS(rdata_008D6F68, rdata_008D6F34, 52);

NFS_COPY_CODE(7224225); // 0x006E3BA1: saved fresh-block catch and rethrow.
NFS_COPY_REF(rdata_008E1AD8);
// Restore 4 physical bytes after the removed run at 0x008E1B28 (196 original bytes).
using Group_008E1AD8WithTail = RdataWithRemovedTail<Rdata_008E1AD8, 4>;
static_assert(sizeof(Group_008E1AD8WithTail) == sizeof(Rdata_008E1AD8) + 4);

NFS_COPY_RDATA(0x008E1AD8)
const Group_008E1AD8WithTail NFS_COPY_NAME(group_008E1AD8_with_tail) = {{
    {{-1, nullptr}, {-1, nullptr}},
    0, nullptr, 0, nfs_code_7224225,
    0, 0, 1, 1, rdata_008E1AD8_ref + 16,
    0x19930520u, 2, rdata_008E1AD8_ref, 1, rdata_008E1AD8_ref + 32,
    0, nullptr
}, {}};
NFS_COPY_ALIAS(rdata_008E1AD8, group_008E1AD8_with_tail, 0);
NFS_COPY_ALIAS(rdata_008E1AE8, rdata_008E1AD8, 16);
NFS_COPY_ALIAS(rdata_008E1AF8, rdata_008E1AD8, 32);
NFS_COPY_ALIAS(rdata_008E1B0C, rdata_008E1AD8, 52);

NFS_COPY_REF(rdata_008E29EC);
// Restore 8 physical bytes after the removed run at 0x008E2A3C (440 original bytes).
using Group_008E29ECWithTail = RdataWithRemovedTail<Rdata_008E29EC, 8>;
static_assert(sizeof(Group_008E29ECWithTail) == sizeof(Rdata_008E29EC) + 8);

NFS_COPY_RDATA(0x008E29EC)
const Group_008E29ECWithTail NFS_COPY_NAME(group_008E29EC_with_tail) = {{
    {{-1, nullptr}, {-1, nullptr}},
    0, nullptr, 0, nullptr,
    0, 0, 1, 1, rdata_008E29EC_ref + 16,
    0x19930520u, 2, rdata_008E29EC_ref, 1, rdata_008E29EC_ref + 32,
    0, nullptr
}, {}};
NFS_COPY_ALIAS(rdata_008E29EC, group_008E29EC_with_tail, 0);
NFS_COPY_ALIAS(rdata_008E29FC, rdata_008E29EC, 16);
NFS_COPY_ALIAS(rdata_008E2A0C, rdata_008E29EC, 32);
NFS_COPY_ALIAS(rdata_008E2A20, rdata_008E29EC, 52);

NFS_COPY_CODE(8889488); // 0x0087A490: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008DD928);
NFS_COPY_RDATA(0x008DD928)
const NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008DD928) = {
    -1, nfs_code_8889488, 0x19930520u, 1, rdata_008DD928_ref,
    0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008DD930, rdata_008DD928, 8);

NFS_COPY_CODE(8889552); // 0x0087A4D0: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008DD970);
NFS_COPY_RDATA(0x008DD970)
const NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008DD970) = {
    -1, nfs_code_8889552, 0x19930520u, 1, rdata_008DD970_ref,
    0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008DD978, rdata_008DD970, 8);

NFS_COPY_CODE(8889584); // 0x0087A4F0: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008DD994);
NFS_COPY_RDATA(0x008DD994)
const NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008DD994) = {
    -1, nfs_code_8889584, 0x19930520u, 1, rdata_008DD994_ref,
    0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008DD99C, rdata_008DD994, 8);

NFS_COPY_CODE(8889616); // 0x0087A510: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008DD9B8);
NFS_COPY_RDATA(0x008DD9B8)
const NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008DD9B8) = {
    -1, nfs_code_8889616, 0x19930520u, 1, rdata_008DD9B8_ref,
    0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008DD9C0, rdata_008DD9B8, 8);

NFS_COPY_CODE(8889456); // 0x0087A470: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008DD904);
NFS_COPY_RDATA(0x008DD904)
const NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008DD904) = {
    -1, nfs_code_8889456, 0x19930520u, 1, rdata_008DD904_ref,
    0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008DD90C, rdata_008DD904, 8);

NFS_COPY_CODE(8889520); // 0x0087A4B0: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008DD94C);
NFS_COPY_RDATA(0x008DD94C)
const NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008DD94C) = {
    -1, nfs_code_8889520, 0x19930520u, 1, rdata_008DD94C_ref,
    0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008DD954, rdata_008DD94C, 8);

NFS_COPY_CODE(8822992); // 0x0086A0D0: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008CC030);
NFS_COPY_RDATA(0x008CC030)
const NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008CC030) = {
    -1, nfs_code_8822992, 0x19930520u, 1, rdata_008CC030_ref,
    0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008CC038, rdata_008CC030, 8);

NFS_COPY_CODE(8823024); // 0x0086A0F0: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008CC054);
NFS_COPY_RDATA(0x008CC054)
const NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008CC054) = {
    -1, nfs_code_8823024, 0x19930520u, 1, rdata_008CC054_ref,
    0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008CC05C, rdata_008CC054, 8);

NFS_COPY_CODE(8823056); // 0x0086A110: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008CC078);
NFS_COPY_RDATA(0x008CC078)
const NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008CC078) = {
    -1, nfs_code_8823056, 0x19930520u, 1, rdata_008CC078_ref,
    0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008CC080, rdata_008CC078, 8);

NFS_COPY_CODE(8823088); // 0x0086A130: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008CC09C);
NFS_COPY_RDATA(0x008CC09C)
const NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008CC09C) = {
    -1, nfs_code_8823088, 0x19930520u, 1, rdata_008CC09C_ref,
    0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008CC0A4, rdata_008CC09C, 8);

NFS_COPY_CODE(8827312); // 0x0086B1B0: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008CD044);
NFS_COPY_RDATA(0x008CD044)
const NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008CD044) = {
    -1, nfs_code_8827312, 0x19930520u, 1, rdata_008CD044_ref,
    0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008CD04C, rdata_008CD044, 8);

NFS_COPY_CODE(8827744); // 0x0086B360: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008CD1F8);
NFS_COPY_RDATA(0x008CD1F8)
const NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008CD1F8) = {
    -1, nfs_code_8827744, 0x19930520u, 1, rdata_008CD1F8_ref,
    0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008CD200, rdata_008CD1F8, 8);

NFS_COPY_CODE(8828128); // 0x0086B4E0: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008CD370);
NFS_COPY_RDATA(0x008CD370)
const NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008CD370) = {
    -1, nfs_code_8828128, 0x19930520u, 1, rdata_008CD370_ref,
    0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008CD378, rdata_008CD370, 8);

NFS_COPY_CODE(8828160); // 0x0086B500: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008CD394);
NFS_COPY_RDATA(0x008CD394)
const NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008CD394) = {
    -1, nfs_code_8828160, 0x19930520u, 1, rdata_008CD394_ref,
    0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008CD39C, rdata_008CD394, 8);

NFS_COPY_CODE(8828416); // 0x0086B600: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008CD4B8);
// Keep 8 physical bytes from the remaining removed gap after 0x008CD4DC.
using Group_008CD4B8WithTail = RdataWithRemovedTail<NativeGuardUnwindInfo, 8>;
static_assert(sizeof(Group_008CD4B8WithTail) == sizeof(NativeGuardUnwindInfo) + 8);
static_assert(offsetof(Group_008CD4B8WithTail, payload) == 0);
NFS_COPY_RDATA(0x008CD4B8)
const Group_008CD4B8WithTail NFS_COPY_NAME(group_008CD4B8_with_tail) = {{
    -1, nfs_code_8828416, 0x19930520u, 1, rdata_008CD4B8_ref,
    0, nullptr, 0, nullptr
}, {}};
NFS_COPY_ALIAS(rdata_008CD4B8, group_008CD4B8_with_tail, 0);
NFS_COPY_ALIAS(rdata_008CD4C0, rdata_008CD4B8, 8);

NFS_COPY_CODE(8833280); // 0x0086C900: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008CE9C8);
// Keep 8 physical bytes from the remaining removed gap after 0x008CE9EC.
using Group_008CE9C8WithTail = RdataWithRemovedTail<NativeGuardUnwindInfo, 8>;
static_assert(sizeof(Group_008CE9C8WithTail) == sizeof(NativeGuardUnwindInfo) + 8);
static_assert(offsetof(Group_008CE9C8WithTail, payload) == 0);
NFS_COPY_RDATA(0x008CE9C8)
const Group_008CE9C8WithTail NFS_COPY_NAME(group_008CE9C8_with_tail) = {{
    -1, nfs_code_8833280, 0x19930520u, 1, rdata_008CE9C8_ref,
    0, nullptr, 0, nullptr
}, {}};
NFS_COPY_ALIAS(rdata_008CE9C8, group_008CE9C8_with_tail, 0);
NFS_COPY_ALIAS(rdata_008CE9D0, rdata_008CE9C8, 8);

NFS_COPY_CODE(8839696); // 0x0086E210: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008D0644);
NFS_COPY_RDATA(0x008D0644)
const NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008D0644) = {
    -1, nfs_code_8839696, 0x19930520u, 1, rdata_008D0644_ref,
    0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008D064C, rdata_008D0644, 8);

NFS_COPY_CODE(8839792); // 0x0086E270: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008D06B0);
NFS_COPY_RDATA(0x008D06B0)
const NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008D06B0) = {
    -1, nfs_code_8839792, 0x19930520u, 1, rdata_008D06B0_ref,
    0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008D06B8, rdata_008D06B0, 8);

NFS_COPY_CODE(8852592); // 0x00871470: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008D33DC);
NFS_COPY_RDATA(0x008D33DC)
const NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008D33DC) = {
    -1, nfs_code_8852592, 0x19930520u, 1, rdata_008D33DC_ref,
    0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008D33E4, rdata_008D33DC, 8);

NFS_COPY_CODE(8852672); // 0x008714C0: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008D342C);
NFS_COPY_RDATA(0x008D342C)
const NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008D342C) = {
    -1, nfs_code_8852672, 0x19930520u, 1, rdata_008D342C_ref,
    0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008D3434, rdata_008D342C, 8);

NFS_COPY_CODE(8852704); // 0x008714E0: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008D3450);
NFS_COPY_RDATA(0x008D3450)
const NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008D3450) = {
    -1, nfs_code_8852704, 0x19930520u, 1, rdata_008D3450_ref,
    0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008D3458, rdata_008D3450, 8);

NFS_COPY_CODE(8852736); // 0x00871500: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008D3474);
NFS_COPY_RDATA(0x008D3474)
const NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008D3474) = {
    -1, nfs_code_8852736, 0x19930520u, 1, rdata_008D3474_ref,
    0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008D347C, rdata_008D3474, 8);

NFS_COPY_CODE(8852768); // 0x00871520: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008D3498);
// Keep 12 physical bytes from the remaining removed gap after 0x008D34BC.
using Group_008D3498WithTail = RdataWithRemovedTail<NativeGuardUnwindInfo, 12>;
static_assert(sizeof(Group_008D3498WithTail) == sizeof(NativeGuardUnwindInfo) + 12);
static_assert(offsetof(Group_008D3498WithTail, payload) == 0);
NFS_COPY_RDATA(0x008D3498)
const Group_008D3498WithTail NFS_COPY_NAME(group_008D3498_with_tail) = {{
    -1, nfs_code_8852768, 0x19930520u, 1, rdata_008D3498_ref,
    0, nullptr, 0, nullptr
}, {}};
NFS_COPY_ALIAS(rdata_008D3498, group_008D3498_with_tail, 0);
NFS_COPY_ALIAS(rdata_008D34A0, rdata_008D3498, 8);

NFS_COPY_CODE(8867120); // 0x00874D30: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008D7240);
NFS_COPY_RDATA(0x008D7240)
const NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008D7240) = {
    -1, nfs_code_8867120, 0x19930520u, 1, rdata_008D7240_ref,
    0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008D7248, rdata_008D7240, 8);

NFS_COPY_CODE(8867152); // 0x00874D50: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008D7264);
NFS_COPY_RDATA(0x008D7264)
const NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008D7264) = {
    -1, nfs_code_8867152, 0x19930520u, 1, rdata_008D7264_ref,
    0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008D726C, rdata_008D7264, 8);

NFS_COPY_CODE(8867184); // 0x00874D70: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008D7288);
NFS_COPY_RDATA(0x008D7288)
const NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008D7288) = {
    -1, nfs_code_8867184, 0x19930520u, 1, rdata_008D7288_ref,
    0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008D7290, rdata_008D7288, 8);

NFS_COPY_CODE(8867216); // 0x00874D90: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008D72AC);
NFS_COPY_RDATA(0x008D72AC)
const NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008D72AC) = {
    -1, nfs_code_8867216, 0x19930520u, 1, rdata_008D72AC_ref,
    0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008D72B4, rdata_008D72AC, 8);

NFS_COPY_CODE(8867248); // 0x00874DB0: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008D72D0);
NFS_COPY_RDATA(0x008D72D0)
const NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008D72D0) = {
    -1, nfs_code_8867248, 0x19930520u, 1, rdata_008D72D0_ref,
    0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008D72D8, rdata_008D72D0, 8);

NFS_COPY_CODE(8867280); // 0x00874DD0: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008D72F4);
NFS_COPY_RDATA(0x008D72F4)
const NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008D72F4) = {
    -1, nfs_code_8867280, 0x19930520u, 1, rdata_008D72F4_ref,
    0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008D72FC, rdata_008D72F4, 8);

NFS_COPY_CODE(8867312); // 0x00874DF0: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008D7318);
NFS_COPY_RDATA(0x008D7318)
const NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008D7318) = {
    -1, nfs_code_8867312, 0x19930520u, 1, rdata_008D7318_ref,
    0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008D7320, rdata_008D7318, 8);

NFS_COPY_CODE(8867344); // 0x00874E10: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008D733C);
NFS_COPY_RDATA(0x008D733C)
const NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008D733C) = {
    -1, nfs_code_8867344, 0x19930520u, 1, rdata_008D733C_ref,
    0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008D7344, rdata_008D733C, 8);

NFS_COPY_CODE(8867376); // 0x00874E30: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008D7360);
NFS_COPY_RDATA(0x008D7360)
const NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008D7360) = {
    -1, nfs_code_8867376, 0x19930520u, 1, rdata_008D7360_ref,
    0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008D7368, rdata_008D7360, 8);

NFS_COPY_CODE(8867408); // 0x00874E50: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008D7384);
NFS_COPY_RDATA(0x008D7384)
const NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008D7384) = {
    -1, nfs_code_8867408, 0x19930520u, 1, rdata_008D7384_ref,
    0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008D738C, rdata_008D7384, 8);

NFS_COPY_CODE(8867440); // 0x00874E70: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008D73A8);
NFS_COPY_RDATA(0x008D73A8)
const NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008D73A8) = {
    -1, nfs_code_8867440, 0x19930520u, 1, rdata_008D73A8_ref,
    0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008D73B0, rdata_008D73A8, 8);

NFS_COPY_CODE(8867504); // 0x00874EB0: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008D73F0);
NFS_COPY_RDATA(0x008D73F0)
const NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008D73F0) = {
    -1, nfs_code_8867504, 0x19930520u, 1, rdata_008D73F0_ref,
    0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008D73F8, rdata_008D73F0, 8);

NFS_COPY_CODE(8867536); // 0x00874ED0: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008D7414);
// Keep 8 physical bytes from the remaining removed gap after 0x008D7438.
using Group_008D7414WithTail = RdataWithRemovedTail<NativeGuardUnwindInfo, 8>;
static_assert(sizeof(Group_008D7414WithTail) == sizeof(NativeGuardUnwindInfo) + 8);
static_assert(offsetof(Group_008D7414WithTail, payload) == 0);
NFS_COPY_RDATA(0x008D7414)
const Group_008D7414WithTail NFS_COPY_NAME(group_008D7414_with_tail) = {{
    -1, nfs_code_8867536, 0x19930520u, 1, rdata_008D7414_ref,
    0, nullptr, 0, nullptr
}, {}};
NFS_COPY_ALIAS(rdata_008D7414, group_008D7414_with_tail, 0);
NFS_COPY_ALIAS(rdata_008D741C, rdata_008D7414, 8);

NFS_COPY_CODE(8872880); // 0x008763B0: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008D8EC4);
NFS_COPY_RDATA(0x008D8EC4)
const NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008D8EC4) = {
    -1, nfs_code_8872880, 0x19930520u, 1, rdata_008D8EC4_ref,
    0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008D8ECC, rdata_008D8EC4, 8);

NFS_COPY_CODE(8872912); // 0x008763D0: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008D8EE8);
NFS_COPY_RDATA(0x008D8EE8)
const NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008D8EE8) = {
    -1, nfs_code_8872912, 0x19930520u, 1, rdata_008D8EE8_ref,
    0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008D8EF0, rdata_008D8EE8, 8);

NFS_COPY_CODE(8872944); // 0x008763F0: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008D8F0C);
NFS_COPY_RDATA(0x008D8F0C)
const NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008D8F0C) = {
    -1, nfs_code_8872944, 0x19930520u, 1, rdata_008D8F0C_ref,
    0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008D8F14, rdata_008D8F0C, 8);

NFS_COPY_CODE(8872976); // 0x00876410: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008D8F30);
NFS_COPY_RDATA(0x008D8F30)
const NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008D8F30) = {
    -1, nfs_code_8872976, 0x19930520u, 1, rdata_008D8F30_ref,
    0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008D8F38, rdata_008D8F30, 8);

NFS_COPY_CODE(8873008); // 0x00876430: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008D8F54);
NFS_COPY_RDATA(0x008D8F54)
const NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008D8F54) = {
    -1, nfs_code_8873008, 0x19930520u, 1, rdata_008D8F54_ref,
    0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008D8F5C, rdata_008D8F54, 8);

NFS_COPY_CODE(8873040); // 0x00876450: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008D8F78);
NFS_COPY_RDATA(0x008D8F78)
const NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008D8F78) = {
    -1, nfs_code_8873040, 0x19930520u, 1, rdata_008D8F78_ref,
    0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008D8F80, rdata_008D8F78, 8);

NFS_COPY_CODE(8875008); // 0x00876C00: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008D99D8);
NFS_COPY_RDATA(0x008D99D8)
const NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008D99D8) = {
    -1, nfs_code_8875008, 0x19930520u, 1, rdata_008D99D8_ref,
    0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008D99E0, rdata_008D99D8, 8);

NFS_COPY_CODE(8875488); // 0x00876DE0: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008D9BD8);
NFS_COPY_RDATA(0x008D9BD8)
const NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008D9BD8) = {
    -1, nfs_code_8875488, 0x19930520u, 1, rdata_008D9BD8_ref,
    0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008D9BE0, rdata_008D9BD8, 8);

NFS_COPY_CODE(8875520); // 0x00876E00: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008D9BFC);
NFS_COPY_RDATA(0x008D9BFC)
const NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008D9BFC) = {
    -1, nfs_code_8875520, 0x19930520u, 1, rdata_008D9BFC_ref,
    0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008D9C04, rdata_008D9BFC, 8);

NFS_COPY_CODE(8876848); // 0x00877330: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008DA14C);
// Keep 12 physical bytes from the remaining removed gap after 0x008DA170.
using Group_008DA14CWithTail = RdataWithRemovedTail<NativeGuardUnwindInfo, 12>;
static_assert(sizeof(Group_008DA14CWithTail) == sizeof(NativeGuardUnwindInfo) + 12);
static_assert(offsetof(Group_008DA14CWithTail, payload) == 0);
NFS_COPY_RDATA(0x008DA14C)
const Group_008DA14CWithTail NFS_COPY_NAME(group_008DA14C_with_tail) = {{
    -1, nfs_code_8876848, 0x19930520u, 1, rdata_008DA14C_ref,
    0, nullptr, 0, nullptr
}, {}};
NFS_COPY_ALIAS(rdata_008DA14C, group_008DA14C_with_tail, 0);
NFS_COPY_ALIAS(rdata_008DA154, rdata_008DA14C, 8);

NFS_COPY_CODE(8877104); // 0x00877430: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008DA26C);
NFS_COPY_RDATA(0x008DA26C)
const NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008DA26C) = {
    -1, nfs_code_8877104, 0x19930520u, 1, rdata_008DA26C_ref,
    0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008DA274, rdata_008DA26C, 8);

NFS_COPY_CODE(8877360); // 0x00877530: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008DA38C);
NFS_COPY_RDATA(0x008DA38C)
const NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008DA38C) = {
    -1, nfs_code_8877360, 0x19930520u, 1, rdata_008DA38C_ref,
    0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008DA394, rdata_008DA38C, 8);

NFS_COPY_CODE(8877616); // 0x00877630: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008DA4AC);
NFS_COPY_RDATA(0x008DA4AC)
const NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008DA4AC) = {
    -1, nfs_code_8877616, 0x19930520u, 1, rdata_008DA4AC_ref,
    0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008DA4B4, rdata_008DA4AC, 8);

NFS_COPY_CODE(8877648); // 0x00877650: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008DA4D0);
NFS_COPY_RDATA(0x008DA4D0)
const NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008DA4D0) = {
    -1, nfs_code_8877648, 0x19930520u, 1, rdata_008DA4D0_ref,
    0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008DA4D8, rdata_008DA4D0, 8);

NFS_COPY_CODE(8877680); // 0x00877670: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008DA4F4);
NFS_COPY_RDATA(0x008DA4F4)
const NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008DA4F4) = {
    -1, nfs_code_8877680, 0x19930520u, 1, rdata_008DA4F4_ref,
    0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008DA4FC, rdata_008DA4F4, 8);

NFS_COPY_CODE(8877712); // 0x00877690: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008DA518);
NFS_COPY_RDATA(0x008DA518)
const NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008DA518) = {
    -1, nfs_code_8877712, 0x19930520u, 1, rdata_008DA518_ref,
    0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008DA520, rdata_008DA518, 8);

NFS_COPY_CODE(8877744); // 0x008776B0: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008DA53C);
NFS_COPY_RDATA(0x008DA53C)
const NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008DA53C) = {
    -1, nfs_code_8877744, 0x19930520u, 1, rdata_008DA53C_ref,
    0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008DA544, rdata_008DA53C, 8);

NFS_COPY_CODE(8877776); // 0x008776D0: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008DA560);
NFS_COPY_RDATA(0x008DA560)
const NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008DA560) = {
    -1, nfs_code_8877776, 0x19930520u, 1, rdata_008DA560_ref,
    0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008DA568, rdata_008DA560, 8);

NFS_COPY_CODE(8877808); // 0x008776F0: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008DA584);
NFS_COPY_RDATA(0x008DA584)
const NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008DA584) = {
    -1, nfs_code_8877808, 0x19930520u, 1, rdata_008DA584_ref,
    0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008DA58C, rdata_008DA584, 8);

NFS_COPY_CODE(8877840); // 0x00877710: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008DA5A8);
NFS_COPY_RDATA(0x008DA5A8)
const NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008DA5A8) = {
    -1, nfs_code_8877840, 0x19930520u, 1, rdata_008DA5A8_ref,
    0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008DA5B0, rdata_008DA5A8, 8);

NFS_COPY_CODE(8877872); // 0x00877730: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008DA5CC);
NFS_COPY_RDATA(0x008DA5CC)
const NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008DA5CC) = {
    -1, nfs_code_8877872, 0x19930520u, 1, rdata_008DA5CC_ref,
    0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008DA5D4, rdata_008DA5CC, 8);

NFS_COPY_CODE(8877904); // 0x00877750: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008DA5F0);
NFS_COPY_RDATA(0x008DA5F0)
const NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008DA5F0) = {
    -1, nfs_code_8877904, 0x19930520u, 1, rdata_008DA5F0_ref,
    0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008DA5F8, rdata_008DA5F0, 8);

NFS_COPY_CODE(8877936); // 0x00877770: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008DA614);
NFS_COPY_RDATA(0x008DA614)
const NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008DA614) = {
    -1, nfs_code_8877936, 0x19930520u, 1, rdata_008DA614_ref,
    0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008DA61C, rdata_008DA614, 8);

NFS_COPY_CODE(8812000); // 0x008675E0: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008C8928);
NFS_COPY_RDATA(0x008C8928)
const NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008C8928) = {
    -1, nfs_code_8812000, 0x19930520u, 1, rdata_008C8928_ref,
    0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008C8930, rdata_008C8928, 8);

NFS_COPY_CODE(8812064); // 0x00867620: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008C8970);
NFS_COPY_RDATA(0x008C8970)
const NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008C8970) = {
    -1, nfs_code_8812064, 0x19930520u, 1, rdata_008C8970_ref,
    0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008C8978, rdata_008C8970, 8);

NFS_COPY_CODE(8812096); // 0x00867640: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008C8994);
NFS_COPY_RDATA(0x008C8994)
const NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008C8994) = {
    -1, nfs_code_8812096, 0x19930520u, 1, rdata_008C8994_ref,
    0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008C899C, rdata_008C8994, 8);

NFS_COPY_CODE(8812128); // 0x00867660: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008C89B8);
NFS_COPY_RDATA(0x008C89B8)
const NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008C89B8) = {
    -1, nfs_code_8812128, 0x19930520u, 1, rdata_008C89B8_ref,
    0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008C89C0, rdata_008C89B8, 8);

NFS_COPY_CODE(8812160); // 0x00867680: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008C89DC);
NFS_COPY_RDATA(0x008C89DC)
const NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008C89DC) = {
    -1, nfs_code_8812160, 0x19930520u, 1, rdata_008C89DC_ref,
    0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008C89E4, rdata_008C89DC, 8);

NFS_COPY_CODE(8812192); // 0x008676A0: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008C8A00);
NFS_COPY_RDATA(0x008C8A00)
const NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008C8A00) = {
    -1, nfs_code_8812192, 0x19930520u, 1, rdata_008C8A00_ref,
    0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008C8A08, rdata_008C8A00, 8);

NFS_COPY_CODE(8812224); // 0x008676C0: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008C8A24);
NFS_COPY_RDATA(0x008C8A24)
const NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008C8A24) = {
    -1, nfs_code_8812224, 0x19930520u, 1, rdata_008C8A24_ref,
    0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008C8A2C, rdata_008C8A24, 8);

NFS_COPY_CODE(8812256); // 0x008676E0: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008C8A48);
NFS_COPY_RDATA(0x008C8A48)
const NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008C8A48) = {
    -1, nfs_code_8812256, 0x19930520u, 1, rdata_008C8A48_ref,
    0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008C8A50, rdata_008C8A48, 8);

NFS_COPY_CODE(8812288); // 0x00867700: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008C8A6C);
NFS_COPY_RDATA(0x008C8A6C)
const NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008C8A6C) = {
    -1, nfs_code_8812288, 0x19930520u, 1, rdata_008C8A6C_ref,
    0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008C8A74, rdata_008C8A6C, 8);

NFS_COPY_CODE(8812320); // 0x00867720: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008C8A90);
NFS_COPY_RDATA(0x008C8A90)
const NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008C8A90) = {
    -1, nfs_code_8812320, 0x19930520u, 1, rdata_008C8A90_ref,
    0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008C8A98, rdata_008C8A90, 8);

NFS_COPY_CODE(8812352); // 0x00867740: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008C8AB4);
NFS_COPY_RDATA(0x008C8AB4)
const NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008C8AB4) = {
    -1, nfs_code_8812352, 0x19930520u, 1, rdata_008C8AB4_ref,
    0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008C8ABC, rdata_008C8AB4, 8);

NFS_COPY_CODE(8812384); // 0x00867760: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008C8AD8);
NFS_COPY_RDATA(0x008C8AD8)
const NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008C8AD8) = {
    -1, nfs_code_8812384, 0x19930520u, 1, rdata_008C8AD8_ref,
    0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008C8AE0, rdata_008C8AD8, 8);

NFS_COPY_CODE(8812544); // 0x00867800: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008C8B8C);
NFS_COPY_RDATA(0x008C8B8C)
const NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008C8B8C) = {
    -1, nfs_code_8812544, 0x19930520u, 1, rdata_008C8B8C_ref,
    0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008C8B94, rdata_008C8B8C, 8);

NFS_COPY_CODE(8812896); // 0x00867960: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008C8D18);
NFS_COPY_RDATA(0x008C8D18)
const NativeGuardUnwindInfo NFS_COPY_NAME(rdata_008C8D18) = {
    -1, nfs_code_8812896, 0x19930520u, 1, rdata_008C8D18_ref,
    0, nullptr, 0, nullptr
};
NFS_COPY_ALIAS(rdata_008C8D20, rdata_008C8D18, 8);

NFS_COPY_CODE(8813120); // 0x00867A40: native static-hash guard cleanup.
NFS_COPY_REF(rdata_008C8DEC);
// Keep 8 physical bytes from the remaining removed gap after 0x008C8E10.
using Group_008C8DECWithTail = RdataWithRemovedTail<NativeGuardUnwindInfo, 8>;
static_assert(sizeof(Group_008C8DECWithTail) == sizeof(NativeGuardUnwindInfo) + 8);
static_assert(offsetof(Group_008C8DECWithTail, payload) == 0);
NFS_COPY_RDATA(0x008C8DEC)
const Group_008C8DECWithTail NFS_COPY_NAME(group_008C8DEC_with_tail) = {{
    -1, nfs_code_8813120, 0x19930520u, 1, rdata_008C8DEC_ref,
    0, nullptr, 0, nullptr
}, {}};
NFS_COPY_ALIAS(rdata_008C8DEC, group_008C8DEC_with_tail, 0);
NFS_COPY_ALIAS(rdata_008C8DF4, rdata_008C8DEC, 8);

NFS_COPY_CODE(6466480);
NFS_COPY_CODE(6469504);
NFS_COPY_CODE(6469888);
NFS_COPY_CODE(6472768);
NFS_COPY_CODE(6474448);
NFS_COPY_CODE(6475984);
NFS_COPY_CODE(6477504);
NFS_COPY_CODE(6479808);
NFS_COPY_CODE(6480320);
NFS_COPY_CODE(6483872);
NFS_COPY_CODE(6486336);
NFS_COPY_CODE(6493520);
NFS_COPY_CODE(6533072);
NFS_COPY_CODE(6572000);

using MessageEventTables = NfsCodePtr[12];
static_assert(sizeof(MessageEventTables) == 0x30);
NFS_COPY_RDATA(0x008A7A9C)
const MessageEventTables NFS_COPY_NAME(rdata_008A7A9C) = {
    &nfs_code_6466480,
    reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EAwardUpgrade),
    &nfs_code_6469504,
    reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EDebugPrint),
    &nfs_code_6469888,
    reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EDebugScreenMessage),
    &nfs_code_6472768,
    reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EEnterBin),
    &nfs_code_6474448,
    reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EFadeScreenOn),
    &nfs_code_6475984,
    reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EHideRaceOverMessage),
};

using MovieAndLoadingEventTables = NfsCodePtr[16];
static_assert(sizeof(MovieAndLoadingEventTables) == 0x40);
NFS_COPY_RDATA(0x008A7B00)
const MovieAndLoadingEventTables NFS_COPY_NAME(movieAndLoadingEventTables) = {
    &nfs_code_6477504,
    reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::ELoadingScreenOn),
    &nfs_code_6479808,
    reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::ENISFreeze),
    &nfs_code_6480320,
    reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::ENISHideCharacter),
    &nfs_code_6483872,
    reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::ENISWolrdGeometry),
    &nfs_code_6572000,
    reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EPlayEndNIS),
    &nfs_code_6486336,
    reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EPlayRaceMovie),
    &nfs_code_6533072,
    reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::ERestartRace),
    &nfs_code_6493520,
    reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EShowSMS),
};
NFS_COPY_ALIAS(rdata_008A7B00, movieAndLoadingEventTables, 0);

NFS_COPY_CODE(6464560);
NFS_COPY_CODE(6464608);
NFS_COPY_CODE(6465872);
NFS_COPY_CODE(6466032);
NFS_COPY_CODE(6467424);
NFS_COPY_CODE(6470352);
NFS_COPY_CODE(6471888);
NFS_COPY_CODE(6477040);
NFS_COPY_CODE(6479328);
NFS_COPY_CODE(6479504);
NFS_COPY_CODE(6480624);
NFS_COPY_CODE(6480832);
NFS_COPY_CODE(6481584);
NFS_COPY_CODE(6482368);
NFS_COPY_CODE(6483072);
NFS_COPY_CODE(6487744);
NFS_COPY_CODE(6489136);
NFS_COPY_CODE(6490976);
NFS_COPY_CODE(6491872);
NFS_COPY_CODE(6494176);
NFS_COPY_CODE(6495872);
NFS_COPY_CODE(6520016);
NFS_COPY_CODE(6520064);
NFS_COPY_CODE(6530512);
NFS_COPY_CODE(6533312);
NFS_COPY_CODE(6533360);
NFS_COPY_CODE(6555088);
NFS_COPY_CODE(6556288);
NFS_COPY_CODE(6556432);
NFS_COPY_CODE(6556480);
NFS_COPY_CODE(6556960);
NFS_COPY_CODE(6557008);
NFS_COPY_CODE(6557056);
NFS_COPY_CODE(6557104);
NFS_COPY_CODE(6557152);
NFS_COPY_CODE(6557200);
NFS_COPY_CODE(6557296);
NFS_COPY_CODE(6557392);
NFS_COPY_CODE(6561040);
NFS_COPY_CODE(6561424);
NFS_COPY_CODE(6561712);
NFS_COPY_CODE(6561984);
NFS_COPY_CODE(6562512);
NFS_COPY_CODE(6562656);
NFS_COPY_CODE(6562704);
NFS_COPY_CODE(6562800);
NFS_COPY_CODE(6562848);
NFS_COPY_CODE(6562896);
NFS_COPY_CODE(6562944);
NFS_COPY_CODE(6562992);
NFS_COPY_CODE(6563376);
NFS_COPY_CODE(6563424);
NFS_COPY_CODE(6568608);
NFS_COPY_CODE(6568656);
NFS_COPY_CODE(6568704);
NFS_COPY_CODE(6568752);
NFS_COPY_CODE(6569056);
NFS_COPY_CODE(6569104);
NFS_COPY_CODE(6569152);
NFS_COPY_CODE(6569472);
NFS_COPY_CODE(6582256);
NFS_COPY_CODE(6584480);
NFS_COPY_CODE(6587744);

// Event names and dispatch tables used by the message registry.
NFS_COPY_RDATA(0x0089F1C0)
const Rdata_0089F1C0 NFS_COPY_NAME(rdata_0089F1C0) = {"SMS_Mailboxes.fng", {}};

NFS_COPY_RDATA(0x008A66F8)
const Rdata_008A66F8 NFS_COPY_NAME(rdata_008A66F8) = {
    &nfs_code_6464560, &nfs_code_8147456, &nfs_code_6464608, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::E911Call)
};

NFS_COPY_RDATA(0x008A67FC)
const Rdata_008A67FC NFS_COPY_NAME(rdata_008A67FC) = {
    "PlayerNum", {}, {&nfs_code_6465872, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EAudioWorldTest)}
};

NFS_COPY_RDATA(0x008A6810)
const Rdata_008A6810 NFS_COPY_NAME(rdata_008A6810) = {
    "EAudioWorldTest", {&nfs_code_6466032, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EAutoSave)}
};

NFS_COPY_RDATA(0x008A6834)
const Rdata_008A6834 NFS_COPY_NAME(rdata_008A6834) = {
    "EAwardUpgrade", {}, {&nfs_code_6520016, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EBailPursuit)}
};

NFS_COPY_RDATA(0x008A6864)
const Rdata_008A6864 NFS_COPY_NAME(rdata_008A6864) = {
    "EBecomeAiCar", {}, {&nfs_code_6568608, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EBecomePlayerCar)}
};

NFS_COPY_RDATA(0x008A687C)
const Rdata_008A687C NFS_COPY_NAME(rdata_008A687C) = {
    "EBecomePlayerCar", {}, {&nfs_code_6568656, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EBecomePursuitCar)}
};

NFS_COPY_RDATA(0x008A68C0)
const Rdata_008A68C0 NFS_COPY_NAME(rdata_008A68C0) = {
    "InitialPos", {}, {&nfs_code_6467424, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EBreakerStopCops)}
};

NFS_COPY_RDATA(0x008A68D4)
const Rdata_008A68D4 NFS_COPY_NAME(rdata_008A68D4) = {
    "EBreakerStopCops", {}, {&nfs_code_6568704, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::ECameraPhotoFinish)}
};

NFS_COPY_RDATA(0x008A68F0)
const Rdata_008A68F0 NFS_COPY_NAME(rdata_008A68F0) = {
    "ECameraPhotoFinish", {}, {&nfs_code_6568752, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::ECameraShake)}
};

NFS_COPY_RDATA(0x008A690C)
const Rdata_008A690C NFS_COPY_NAME(rdata_008A690C) = {
    "ECameraShake", {}, {&nfs_code_6520064, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::ECellCall)}
};

NFS_COPY_RDATA(0x008A6948)
const Rdata_008A6948 NFS_COPY_NAME(rdata_008A6948) = {
    "EChangeState", {}, {&nfs_code_6569056, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::ECinematicMoment)}
};

NFS_COPY_RDATA(0x008A6960)
const Rdata_008A6960 NFS_COPY_NAME(rdata_008A6960) = {
    "ECinematicMoment", {}, {&nfs_code_6555088, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::ECollision)}
};

NFS_COPY_RDATA(0x008A69F8)
const Rdata_008A69F8 NFS_COPY_NAME(rdata_008A69F8) = {
    "EDebugScreenMessage", {&nfs_code_6470352, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EDeliverMessage)}
};

NFS_COPY_RDATA(0x008A6AE8)
const Rdata_008A6AE8 NFS_COPY_NAME(rdata_008A6AE8) = {
    "EEnableModeling", {&nfs_code_6471888, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EEnableTrigger)}
};

NFS_COPY_RDATA(0x008A6B64)
const Rdata_008A6B64 NFS_COPY_NAME(rdata_008A6B64) = {
    "EEnterBin", {}, {&nfs_code_6569104, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EEnterEngagableTrigger)}
};

NFS_COPY_RDATA(0x008A6B78)
const Rdata_008A6B78 NFS_COPY_NAME(rdata_008A6B78) = {
    "EEnterEngagableTrigger", {}, {&nfs_code_6569152, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EExitEngagableTrigger)}
};

NFS_COPY_RDATA(0x008A6CF0)
const Rdata_008A6CF0 NFS_COPY_NAME(rdata_008A6CF0) = {
    "EGTriggerInternal", {}, {&nfs_code_6556288, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EHideObject)}
};

NFS_COPY_RDATA(0x008A6D90)
const Rdata_008A6D90 NFS_COPY_NAME(rdata_008A6D90) = {
    "EJumpToStrategyFlow", {&nfs_code_6556432, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EKillJoint)}
};

NFS_COPY_RDATA(0x008A6DAC)
const Rdata_008A6DAC NFS_COPY_NAME(rdata_008A6DAC) = {
    "EKillJoint", {}, {&nfs_code_6556480, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EKillObject)}
};

NFS_COPY_RDATA(0x008A6DD4)
const Rdata_008A6DD4 NFS_COPY_NAME(rdata_008A6DD4) = {
    "EKnockoutRacer", {}, {&nfs_code_6477040, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::ELoadingScreenOff)}
};

NFS_COPY_RDATA(0x008A6E00)
const Rdata_008A6E00 NFS_COPY_NAME(rdata_008A6E00) = {
    "ELoadingScreenOn", {}, {&nfs_code_6556960, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::ELoadLost)}
};

NFS_COPY_RDATA(0x008A6E1C)
const Rdata_008A6E1C NFS_COPY_NAME(rdata_008A6E1C) = {
    "ELoadLost", {}, {&nfs_code_6557008, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EMissShift)}
};

NFS_COPY_RDATA(0x008A6E54)
const Rdata_008A6E54 NFS_COPY_NAME(rdata_008A6E54) = {
    "Vector", {}, {reinterpret_cast<NfsCodePtr>(&::nfs::message::VectorEvent::RetireStorage), reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EMomentStrm)}
};

NFS_COPY_RDATA(0x008A6F18)
const Rdata_008A6F18 NFS_COPY_NAME(rdata_008A6F18) = {
    "ENISCopLights", {}, {&nfs_code_6557056, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::ENISDetach)}
};

NFS_COPY_RDATA(0x008A6F30)
const Rdata_008A6F30 NFS_COPY_NAME(rdata_008A6F30) = {
    "ENISDetach", {}, {&nfs_code_6479328, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::ENISDetail)}
};

NFS_COPY_RDATA(0x008A6F44)
const Rdata_008A6F44 NFS_COPY_NAME(rdata_008A6F44) = {
    "ENISDetail", {}, {&nfs_code_6479504, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::ENISFakeFar)}
};

NFS_COPY_RDATA(0x008A6F84)
const Rdata_008A6F84 NFS_COPY_NAME(rdata_008A6F84) = {
    "ENISLights", {}, {&nfs_code_6480624, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::ENISMotionBlur)}
};

NFS_COPY_RDATA(0x008A6FB8)
const Rdata_008A6FB8 NFS_COPY_NAME(rdata_008A6FB8) = {
    "ENISNitro", {}, {&nfs_code_6480832, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::ENISNukeSmack)}
};

NFS_COPY_RDATA(0x008A7000)
const Rdata_008A7000 NFS_COPY_NAME(rdata_008A7000) = {
    "ENISPixelate", {}, {&nfs_code_6481584, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::ENISPlayEffect)}
};

NFS_COPY_RDATA(0x008A7030)
const Rdata_008A7030 NFS_COPY_NAME(rdata_008A7030) = {
    "ENISRain", {}, {&nfs_code_6557104, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::ENISReattach)}
};

NFS_COPY_RDATA(0x008A7044)
const Rdata_008A7044 NFS_COPY_NAME(rdata_008A7044) = {
    "ENISReattach", {}, {&nfs_code_6482368, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::ENISRoadNoise)}
};

NFS_COPY_RDATA(0x008A709C)
const Rdata_008A709C NFS_COPY_NAME(rdata_008A709C) = {
    "ENISStopEffects", {&nfs_code_6483072, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::ENISTimeOfDay)}
};

NFS_COPY_RDATA(0x008A70F8)
const Rdata_008A70F8 NFS_COPY_NAME(rdata_008A70F8) = {
    "ENISWorldAnimTrigger", {}, {&nfs_code_6530512, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EPause)}
};

NFS_COPY_RDATA(0x008A7118)
const Rdata_008A7118 NFS_COPY_NAME(rdata_008A7118) = {
    "EPause", {}, {&nfs_code_6557152, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EPerfectLaunch)}
};

NFS_COPY_RDATA(0x008A7128)
const Rdata_008A7128 NFS_COPY_NAME(rdata_008A7128) = {
    "EPerfectLaunch", {}, {&nfs_code_6557200, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EPerfectShift)}
};

NFS_COPY_RDATA(0x008A7164)
const Rdata_008A7164 NFS_COPY_NAME(rdata_008A7164) = {
    "EPlayerAirborne", {&nfs_code_6557296, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EPlayerShift)}
};

NFS_COPY_RDATA(0x008A7194)
const Rdata_008A7194 NFS_COPY_NAME(rdata_008A7194) = {
    "EPlayerTriggeredNOS", {&nfs_code_6557392, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EPlayObjectEffect)}
};

NFS_COPY_RDATA(0x008A71EC)
const Rdata_008A71EC NFS_COPY_NAME(rdata_008A71EC) = {
    "EProcessAreaStimulus", {}, {&nfs_code_6582256, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EProcessStimulus)}
};

NFS_COPY_RDATA(0x008A7230)
const Rdata_008A7230 NFS_COPY_NAME(rdata_008A7230) = {
    "EQuitDemo", {}, {&nfs_code_6487744, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EQuitToFE)}
};

NFS_COPY_RDATA(0x008A72D0)
const Rdata_008A72D0 NFS_COPY_NAME(rdata_008A72D0) = {
    "EReloadGame", {reinterpret_cast<NfsCodePtr>(&::nfs::init::ReloadGameEvent::DeleteEntry), reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EReloadHud)}
};

NFS_COPY_RDATA(0x008A72F0)
const Rdata_008A72F0 NFS_COPY_NAME(rdata_008A72F0) = {
    "SoundID", {&nfs_code_6569472, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EReportInfraction)}
};

NFS_COPY_RDATA(0x008A7314)
const Rdata_008A7314 NFS_COPY_NAME(rdata_008A7314) = {
    "EReportMilestoneAtStake", {&nfs_code_6489136, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::ERequestEventInfoDialog)}
};

NFS_COPY_RDATA(0x008A736C)
const Rdata_008A736C NFS_COPY_NAME(rdata_008A736C) = {
    "EResetProps", {&nfs_code_6561424, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EResetSequencer)}
};

NFS_COPY_RDATA(0x008A7380)
const Rdata_008A7380 NFS_COPY_NAME(rdata_008A7380) = {
    "EResetSequencer", {&nfs_code_6584480, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EResetSystem)}
};

NFS_COPY_RDATA(0x008A73B8)
const Rdata_008A73B8 NFS_COPY_NAME(rdata_008A73B8) = {
    "ERestartRace", {}, {&nfs_code_6587744, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EScheduleEvent)}
};

NFS_COPY_RDATA(0x008A7400)
const Rdata_008A7400 NFS_COPY_NAME(rdata_008A7400) = {
    "AutoSpawnMode", {}, {&nfs_code_6490976, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::ESetCopAutoSpawnMode)}
};

NFS_COPY_RDATA(0x008A7478)
const Rdata_008A7478 NFS_COPY_NAME(rdata_008A7478) = {
    "ESetSimRate", {&nfs_code_6561712, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EShockObject)}
};

NFS_COPY_RDATA(0x008A749C)
const Rdata_008A749C NFS_COPY_NAME(rdata_008A749C) = {
    "Marketing1.fng", {}, {&nfs_code_6491872, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EShowMarketingScreen)}
};

NFS_COPY_RDATA(0x008A7500)
const Rdata_008A7500 NFS_COPY_NAME(rdata_008A7500) = {
    "EShowRaceCountdown", {}, {&nfs_code_6533312, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EShowRaceOverMessage)}
};

NFS_COPY_RDATA(0x008A7554)
const Rdata_008A7554 NFS_COPY_NAME(rdata_008A7554) = {
    "EShowSMS", {}, {&nfs_code_6533360, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EShowTimeExtension)}
};

NFS_COPY_RDATA(0x008A7584)
const Rdata_008A7584 NFS_COPY_NAME(rdata_008A7584) = {
    "ESimulate", {}, {&nfs_code_6494176, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::ESndGameState)}
};

NFS_COPY_RDATA(0x008A7598)
const Rdata_008A7598 NFS_COPY_NAME(rdata_008A7598) = {
    "ESndGameState", {}, {&nfs_code_6562656, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::ESpawnExplosion)}
};

NFS_COPY_RDATA(0x008A75B0)
const Rdata_008A75B0 NFS_COPY_NAME(rdata_008A75B0) = {
    "ESpawnExplosion", {&nfs_code_6562704, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::ESpawnFragment)}
};

NFS_COPY_RDATA(0x008A75D8)
const Rdata_008A75D8 NFS_COPY_NAME(rdata_008A75D8) = {
    "ESpawnSmackable", {&nfs_code_6562800, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EStopObjectEffect)}
};

NFS_COPY_RDATA(0x008A75F0)
const Rdata_008A75F0 NFS_COPY_NAME(rdata_008A75F0) = {
    "EStopObjectEffect", {}, {&nfs_code_6562848, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EStopObjectEffects)}
};

NFS_COPY_RDATA(0x008A7620)
const Rdata_008A7620 NFS_COPY_NAME(rdata_008A7620) = {
    "Part", {}, {&nfs_code_6495872, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::ETerminateMusic)}
};

NFS_COPY_RDATA(0x008A7654)
const Rdata_008A7654 NFS_COPY_NAME(rdata_008A7654) = {
    "ETips", {}, {&nfs_code_6562896, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::ETireBlown)}
};

NFS_COPY_RDATA(0x008A7664)
const Rdata_008A7664 NFS_COPY_NAME(rdata_008A7664) = {
    "ETireBlown", {}, {&nfs_code_6562944, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::ETirePunctured)}
};

NFS_COPY_RDATA(0x008A7678)
const Rdata_008A7678 NFS_COPY_NAME(rdata_008A7678) = {
    "ETirePunctured", {}, {&nfs_code_6562992, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::ETriggerMomentNIS)}
};

NFS_COPY_RDATA(0x008A76D8)
const Rdata_008A76D8 NFS_COPY_NAME(rdata_008A76D8) = {
    "EVehicleDestroyed", {}, {&nfs_code_6563376, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EVehicleReset)}
};

NFS_COPY_RDATA(0x008A76F4)
const Rdata_008A76F4 NFS_COPY_NAME(rdata_008A76F4) = {
    "EVehicleReset", {}, {&nfs_code_6563424, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EWakeObject)}
};

NFS_COPY_RDATA(0x008A7DC4)
const Rdata_008A7DC4 NFS_COPY_NAME(rdata_008A7DC4) = {
    &nfs_code_6561040, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EReportMilestoneAtStake), &nfs_code_6561984, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EShowMilestones),
    &nfs_code_6562512, reinterpret_cast<NfsCodePtr>(&::nfs::message::event_names::EShowResults)
};

NFS_COPY_RDATA(0x008A6A7C)
const Rdata_008A6A7C NFS_COPY_NAME(introRaceEventName) = "EDispIntroRace";
NFS_COPY_ALIAS(rdata_008A6A7C, introRaceEventName, 0);


NFS_COPY_CODE(6720304);
NFS_COPY_CODE(4893392);
NFS_COPY_CODE(4893408);
NFS_COPY_CODE(6720448);
NFS_COPY_CODE(6720432);
NFS_COPY_CODE(6750400);

NFS_COPY_RDATA(0x008A9478)
const message::BehaviorTransformNoticeTable NFS_COPY_NAME(behaviorTransformNoticeTable) = {
    &nfs_code_6720304, &nfs_code_4893392, &nfs_code_4893408,
    &nfs_code_6720448, &nfs_code_6720432, &nfs_code_6750400,
};
NFS_COPY_ALIAS(rdata_008A9478, behaviorTransformNoticeTable, 0);

using JackKnifeEventNameStorage = char[12];
NFS_COPY_RDATA(0x00890D48)
constinit const JackKnifeEventNameStorage NFS_COPY_NAME(jackKnifeEventName) = "MJackKnife";

NFS_COPY_CODE(6423360);
NFS_COPY_CODE(6423504);
NFS_COPY_CODE(6423488);
NFS_COPY_CODE(6465360);
NFS_COPY_RDATA(0x008A6738)
const Rdata_008A6738 NFS_COPY_NAME(placementEventTable) = {
    &nfs_code_6423360, &nfs_code_4893392, &nfs_code_4893408, &nfs_code_6423504,
    &nfs_code_6423488, &nfs_code_6465360
};
NFS_COPY_ALIAS(rdata_008A6738, placementEventTable, 0);

NFS_COPY_CODE(6556384);
NFS_COPY_CODE(6432000);
using JointEventBaseTableStorage = NfsCodePtr[2];
NFS_COPY_RDATA(0x008A6D70)
const JointEventBaseTableStorage NFS_COPY_NAME(jointEventBaseTable) = {&nfs_code_6556384, &nfs_code_6432000};

NFS_COPY_CODE(6559632);
NFS_COPY_CODE(6438736);
using PursuitBreakerEventBaseTableStorage = NfsCodePtr[2];
NFS_COPY_RDATA(0x008A7DA0)
const PursuitBreakerEventBaseTableStorage NFS_COPY_NAME(pursuitBreakerEventBaseTable) = {&nfs_code_6559632, &nfs_code_6438736};

using EnterSafeHouseMessageNameStorage = char[16];
NFS_COPY_RDATA(0x008A0538)
const EnterSafeHouseMessageNameStorage NFS_COPY_NAME(enterSafeHouseMessageName) = "MEnterSafeHouse";

}  // namespace nfs::copy
