// .rdata: nis.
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
#include "game/nis/modeblend_storage.h"
#include "game/nis/blacklist_intro_nis_name.h"
#include "game/nis/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/nis/nisactivity.h"
#include "game/nis/sequence_names.h"

namespace nfs::copy {

NFS_COPY_RDATA(0x008B268C)
const Rdata_008B268C NFS_COPY_NAME(nisModeBlendCompletionRatio) = {0.375f};
NFS_COPY_ALIAS(rdata_008B268C, nisModeBlendCompletionRatio, 0);

NFS_COPY_RDATA(0x008933DC)
const Rdata_008933DC NFS_COPY_NAME(blacklistIntroNisName) = {"IntroNisBL", {}};
NFS_COPY_ALIAS(rdata_008933DC, blacklistIntroNisName, 0);

NFS_COPY_RDATA(0x008988B4)
const Rdata_008988B4 NFS_COPY_NAME(rdata_008988B4) = "EndingNis04";

NFS_COPY_RDATA(0x008988C0)
const Rdata_008988C0 NFS_COPY_NAME(rdata_008988C0) = "EndingNis03";

NFS_COPY_RDATA(0x008988CC)
const Rdata_008988CC NFS_COPY_NAME(rdata_008988CC) = "EndingNis02";

NFS_COPY_RDATA(0x008988D8)
const Rdata_008988D8 NFS_COPY_NAME(rdata_008988D8) = "EndingNis01";

NFS_COPY_RDATA(0x008988E4)
const Rdata_008988E4 NFS_COPY_NAME(rdata_008988E4) = {"ArrestM23b", {}};

NFS_COPY_RDATA(0x008988F0)
const Rdata_008988F0 NFS_COPY_NAME(rdata_008988F0) = {"ArrestM23", {}};

NFS_COPY_RDATA(0x008988FC)
const Rdata_008988FC NFS_COPY_NAME(rdata_008988FC) = {"IntroNisBL16", {}};

NFS_COPY_RDATA(0x0089890C)
const Rdata_0089890C NFS_COPY_NAME(rdata_0089890C) = {"IntroNisBL15", {}};

NFS_COPY_RDATA(0x0089891C)
const Rdata_0089891C NFS_COPY_NAME(rdata_0089891C) = {"IntroNisBL14", {}};

NFS_COPY_RDATA(0x0089892C)
const Rdata_0089892C NFS_COPY_NAME(rdata_0089892C) = {"IntroNisBL13", {}};

NFS_COPY_RDATA(0x0089893C)
const Rdata_0089893C NFS_COPY_NAME(rdata_0089893C) = {"IntroNisBL12", {}};

NFS_COPY_RDATA(0x0089894C)
const Rdata_0089894C NFS_COPY_NAME(rdata_0089894C) = {"IntroNisBL11", {}};

NFS_COPY_RDATA(0x0089895C)
const Rdata_0089895C NFS_COPY_NAME(rdata_0089895C) = {"IntroNisBL10", {}};

NFS_COPY_RDATA(0x0089896C)
const Rdata_0089896C NFS_COPY_NAME(rdata_0089896C) = {"IntroNisBL09", {}};

NFS_COPY_RDATA(0x0089897C)
const Rdata_0089897C NFS_COPY_NAME(rdata_0089897C) = {"IntroNisBL08", {}};

NFS_COPY_RDATA(0x0089898C)
const Rdata_0089898C NFS_COPY_NAME(rdata_0089898C) = "IntroNisBL07End";

NFS_COPY_RDATA(0x0089899C)
const Rdata_0089899C NFS_COPY_NAME(rdata_0089899C) = {"IntroNisBL07", {}};

NFS_COPY_RDATA(0x008989AC)
const Rdata_008989AC NFS_COPY_NAME(rdata_008989AC) = "IntroNisBL06End";

NFS_COPY_RDATA(0x008989BC)
const Rdata_008989BC NFS_COPY_NAME(rdata_008989BC) = {"IntroNisBL06", {}};

NFS_COPY_RDATA(0x008989CC)
const Rdata_008989CC NFS_COPY_NAME(rdata_008989CC) = {"IntroNisBL05", {}};

NFS_COPY_RDATA(0x008989DC)
const Rdata_008989DC NFS_COPY_NAME(rdata_008989DC) = {"IntroNisBL04", {}};

NFS_COPY_RDATA(0x008989EC)
const Rdata_008989EC NFS_COPY_NAME(rdata_008989EC) = {"IntroNisBL03", {}};

NFS_COPY_RDATA(0x008989FC)
const Rdata_008989FC NFS_COPY_NAME(rdata_008989FC) = {"IntroNisBL02", {}};

NFS_COPY_RDATA(0x00898A0C)
const Rdata_00898A0C NFS_COPY_NAME(rdata_00898A0C) = {"IntroNisBL01", {}};

NFS_COPY_RDATA(0x00898A1C)
const Rdata_00898A1C NFS_COPY_NAME(rdata_00898A1C) = {"OPMRivalIntro", {}};

NFS_COPY_RDATA(0x00898A2C)
const Rdata_00898A2C NFS_COPY_NAME(rdata_00898A2C) = {"GarageExit", {}};

NFS_COPY_RDATA(0x00898A38)
const Rdata_00898A38 NFS_COPY_NAME(rdata_00898A38) = "GarageEnter";

NFS_COPY_RDATA(0x00898A44)
const Rdata_00898A44 NFS_COPY_NAME(rdata_00898A44) = {"IntroNisToll01", {}};

NFS_COPY_RDATA(0x00898A70)
const Rdata_00898A70 NFS_COPY_NAME(rdata_00898A70) = {"Flythrough", 0x00};

NFS_COPY_RDATA(0x00898A88)
const Rdata_00898A88 NFS_COPY_NAME(rdata_00898A88) = {"IntroNis09", {}};

NFS_COPY_RDATA(0x00898A94)
const Rdata_00898A94 NFS_COPY_NAME(rdata_00898A94) = {"IntroNis08", {}};

NFS_COPY_RDATA(0x00898AA0)
const Rdata_00898AA0 NFS_COPY_NAME(rdata_00898AA0) = {"IntroNis07", {}};

NFS_COPY_RDATA(0x00898AAC)
const Rdata_00898AAC NFS_COPY_NAME(rdata_00898AAC) = {"IntroNis06", {}};

NFS_COPY_RDATA(0x00898AB8)
const Rdata_00898AB8 NFS_COPY_NAME(rdata_00898AB8) = {"IntroNis05", {}};

NFS_COPY_RDATA(0x00898AC4)
const Rdata_00898AC4 NFS_COPY_NAME(rdata_00898AC4) = {"IntroNis04", {}};

NFS_COPY_RDATA(0x00898AD0)
const Rdata_00898AD0 NFS_COPY_NAME(rdata_00898AD0) = {"IntroNis03", {}};

NFS_COPY_RDATA(0x00898ADC)
const Rdata_00898ADC NFS_COPY_NAME(rdata_00898ADC) = {"IntroNis02", {}};

NFS_COPY_RDATA(0x00898AE8)
const Rdata_00898AE8 NFS_COPY_NAME(rdata_00898AE8) = {"IntroNis01", {}};

NFS_COPY_RDATA(0x00898AF4)
const Rdata_00898AF4 NFS_COPY_NAME(rdata_00898AF4) = {"GenericStart", {}};

NFS_COPY_RDATA(0x008B0744)
const Rdata_008B0744 NFS_COPY_NAME(rdata_008B0744) = {"NIS Play Intro", {}};

NFS_COPY_RDATA(0x008B0754)
const Rdata_008B0754 NFS_COPY_NAME(rdata_008B0754) = {"NIS Play Story", {}};

NFS_COPY_RDATA(0x008B0764)
const Rdata_008B0764 NFS_COPY_NAME(rdata_008B0764) = {"NIS Play BLK", {}};

NFS_COPY_RDATA(0x008B0774)
const Rdata_008B0774 NFS_COPY_NAME(rdata_008B0774) = "NIS Play Arrest";

NFS_COPY_RDATA(0x008B0784)
const Rdata_008B0784 NFS_COPY_NAME(rdata_008B0784) = {"NIS Load DDay", {}};

NFS_COPY_RDATA(0x008B0D44)
const Rdata_008B0D44 NFS_COPY_NAME(rdata_008B0D44) = {"DDAY flyin", {}};

NFS_COPY_RDATA(0x008B0D50)
const Rdata_008B0D50 NFS_COPY_NAME(rdata_008B0D50) = "IntroNisFlyInDD";

NFS_COPY_RDATA(0x008B0E50)
const Rdata_008B0E50 NFS_COPY_NAME(rdata_008B0E50) = {
    90.0f, {0x42340000u, 0x42b40000u}
};

NFS_COPY_RDATA(0x008B0E60)
const Rdata_008B0E60 NFS_COPY_NAME(rdata_008B0E60) = {45.0f, 0x42b40000u};

NFS_COPY_RDATA(0x008B0E68)
const float NFS_COPY_NAME(rdata_008B0E68) = 32.0f;

NFS_COPY_RDATA(0x008B0E6C)
const float NFS_COPY_NAME(rdata_008B0E6C) = 2.5f;

NFS_COPY_RDATA(0x008B0E74)
const float NFS_COPY_NAME(rdata_008B0E74) = 600.0f;

NFS_COPY_RDATA(0x008B0EA0)
const Rdata_008B0EA0 NFS_COPY_NAME(rdata_008B0EA0) = {"DispIntroRace", {}};

NFS_COPY_RDATA(0x008B0EB0)
const Rdata_008B0EB0 NFS_COPY_NAME(rdata_008B0EB0) = {"D_Day", {}};

NFS_COPY_RDATA(0x008B107C)
const Rdata_008B107C NFS_COPY_NAME(rdata_008B107C) = {
    "ExtraCops_SwarmingReplyFollow", {}
};

NFS_COPY_RDATA(0x008B10B8)
const Rdata_008B10B8 NFS_COPY_NAME(rdata_008B10B8) = "ExtraCops_SwarmingReply";

NFS_COPY_RDATA(0x008B1100)
const Rdata_008B1100 NFS_COPY_NAME(rdata_008B1100) = {
    "Interrupts_StaticInterrupt", {}
};

NFS_COPY_RDATA(0x008B111C)
const Rdata_008B111C NFS_COPY_NAME(rdata_008B111C) =
    "Interrupts_InterruptRamHigh";

NFS_COPY_RDATA(0x008B1138)
const Rdata_008B1138 NFS_COPY_NAME(rdata_008B1138) = {
    "Interrupts_InterruptRam_TB", {}
};

NFS_COPY_RDATA(0x008B1154)
const Rdata_008B1154 NFS_COPY_NAME(rdata_008B1154) = {
    "Interrupts_InterruptRam_SS", {}
};

NFS_COPY_RDATA(0x008B1170)
const Rdata_008B1170 NFS_COPY_NAME(rdata_008B1170) = {
    "Interrupts_InterruptRam_HO", {}
};

NFS_COPY_RDATA(0x008B118C)
const Rdata_008B118C NFS_COPY_NAME(rdata_008B118C) = {
    "Interrupts_InterruptRam_RE", {}
};

NFS_COPY_RDATA(0x008B11A8)
const Rdata_008B11A8 NFS_COPY_NAME(rdata_008B11A8) = "Interrupts_InterruptRam";

NFS_COPY_RDATA(0x008B11C0)
const Rdata_008B11C0 NFS_COPY_NAME(rdata_008B11C0) = {
    "Interrupts_Interrupt", {}
};

NFS_COPY_RDATA(0x008B11EC)
const Rdata_008B11EC NFS_COPY_NAME(rdata_008B11EC) =
    "HeliSpecific_HeliBullhornArrest";

NFS_COPY_RDATA(0x008B120C)
const Rdata_008B120C NFS_COPY_NAME(rdata_008B120C) =
    "HeliSpecific_HeliQuadrentMoving";

NFS_COPY_RDATA(0x008B122C)
const Rdata_008B122C NFS_COPY_NAME(rdata_008B122C) = {
    "HeliSpecific_HeliQuadrent", {}
};

NFS_COPY_RDATA(0x008B1248)
const Rdata_008B1248 NFS_COPY_NAME(rdata_008B1248) = {
    "HeliSpecific_HeliHazardAlert", {}
};

NFS_COPY_RDATA(0x008B1268)
const Rdata_008B1268 NFS_COPY_NAME(rdata_008B1268) = {
    "HeliSpecific_HeliSpotter", {}
};

NFS_COPY_RDATA(0x008B1284)
const Rdata_008B1284 NFS_COPY_NAME(rdata_008B1284) = {
    "HeliSpecific_HeliSwarming", {}
};

NFS_COPY_RDATA(0x008B12A0)
const Rdata_008B12A0 NFS_COPY_NAME(rdata_008B12A0) = {
    "HeliSpecific_HeliBailout", {}
};

NFS_COPY_RDATA(0x008B12BC)
const Rdata_008B12BC NFS_COPY_NAME(rdata_008B12BC) = {
    "HeliSpecific_HeliIntentToBail", {}
};

NFS_COPY_RDATA(0x008B12DC)
const Rdata_008B12DC NFS_COPY_NAME(rdata_008B12DC) =
    "HeliSpecific_HeliLostVisual";

NFS_COPY_RDATA(0x008B12F8)
const Rdata_008B12F8 NFS_COPY_NAME(rdata_008B12F8) = {
    "HeliSpecific_HeliSelfStrategy", {}
};

NFS_COPY_RDATA(0x008B1318)
const Rdata_008B1318 NFS_COPY_NAME(rdata_008B1318) = {
    "AnytimeEvents_DispJurisShift", {}
};

NFS_COPY_RDATA(0x008B1338)
const Rdata_008B1338 NFS_COPY_NAME(rdata_008B1338) =
    "AnytimeEvents_DirectionHigh";

NFS_COPY_RDATA(0x008B1354)
const Rdata_008B1354 NFS_COPY_NAME(rdata_008B1354) = {
    "AnytimeEvents_HeatJump", {}
};

NFS_COPY_RDATA(0x008B136C)
const Rdata_008B136C NFS_COPY_NAME(rdata_008B136C) =
    "AnytimeEvents_WeatherReport";

NFS_COPY_RDATA(0x008B1388)
const Rdata_008B1388 NFS_COPY_NAME(rdata_008B1388) = {
    "AnytimeEvents_SuspectBrake", {}
};

NFS_COPY_RDATA(0x008B13BC)
const Rdata_008B13BC NFS_COPY_NAME(rdata_008B13BC) =
    "AnytimeEvents_OffroadMoment";

NFS_COPY_RDATA(0x008B13D8)
const Rdata_008B13D8 NFS_COPY_NAME(rdata_008B13D8) =
    "AnytimeEvents_DriverHistory";

NFS_COPY_RDATA(0x008B13F4)
const Rdata_008B13F4 NFS_COPY_NAME(rdata_008B13F4) = {
    "AnytimeEvents_SuspectBehaviour", {}
};

NFS_COPY_RDATA(0x008B1414)
const Rdata_008B1414 NFS_COPY_NAME(rdata_008B1414) = {
    "AnytimeEvents_FocusChange", {}
};

NFS_COPY_RDATA(0x008B1430)
const Rdata_008B1430 NFS_COPY_NAME(rdata_008B1430) = {
    "AnytimeEvents_BailoutDeny", {}
};

NFS_COPY_RDATA(0x008B1464)
const Rdata_008B1464 NFS_COPY_NAME(rdata_008B1464) = {
    "AnytimeEvents_IntentToRam", {}
};

NFS_COPY_RDATA(0x008B14B4)
const Rdata_008B14B4 NFS_COPY_NAME(rdata_008B14B4) = {
    "AnytimeEvents_UnitDisabled", {}
};

NFS_COPY_RDATA(0x008B14D0)
const Rdata_008B14D0 NFS_COPY_NAME(rdata_008B14D0) = {
    "AnytimeEvents_DispPursEscGen", {}
};

NFS_COPY_RDATA(0x008B156C)
const Rdata_008B156C NFS_COPY_NAME(rdata_008B156C) = {
    "AnytimeEvents_RegainVisual", {}
};

NFS_COPY_RDATA(0x008B1588)
const Rdata_008B1588 NFS_COPY_NAME(rdata_008B1588) = {
    "AnytimeEvents_LostVisual", {}
};

NFS_COPY_RDATA(0x008B15A4)
const Rdata_008B15A4 NFS_COPY_NAME(rdata_008B15A4) =
    "AnytimeEvents_SuspectOutrun";

NFS_COPY_RDATA(0x008B15C0)
const Rdata_008B15C0 NFS_COPY_NAME(rdata_008B15C0) = {
    "AnytimeEvents_SuspectUTurn", {}
};

NFS_COPY_RDATA(0x008B1650)
const Rdata_008B1650 NFS_COPY_NAME(rdata_008B1650) = {
    "AnytimeEvents_PursuitUpdateRep", {}
};

NFS_COPY_RDATA(0x008B1690)
const Rdata_008B1690 NFS_COPY_NAME(rdata_008B1690) = {
    "AnytimeEvents_CollWorld_Flip", {}
};

NFS_COPY_RDATA(0x008B16B0)
const Rdata_008B16B0 NFS_COPY_NAME(rdata_008B16B0) =
    "AnytimeEvents_CollWorld_Air";

NFS_COPY_RDATA(0x008B16CC)
const Rdata_008B16CC NFS_COPY_NAME(rdata_008B16CC) = {
    "AnytimeEvents_CollWorld_Spin", {}
};

NFS_COPY_RDATA(0x008B16EC)
const Rdata_008B16EC NFS_COPY_NAME(rdata_008B16EC) = {
    "AnytimeEvents_CollWorld_Civi", {}
};

NFS_COPY_RDATA(0x008B172C)
const Rdata_008B172C NFS_COPY_NAME(rdata_008B172C) = {
    "Arrest_DispArrestReply", {}
};

NFS_COPY_RDATA(0x008B1744)
const Rdata_008B1744 NFS_COPY_NAME(rdata_008B1744) = {"Arrest_Arrest", {}};

NFS_COPY_RDATA(0x008B1754)
const Rdata_008B1754 NFS_COPY_NAME(rdata_008B1754) = {
    "Arrest_BullhornArrest", {}
};

NFS_COPY_RDATA(0x008B176C)
const Rdata_008B176C NFS_COPY_NAME(rdata_008B176C) = {
    "Outcome_StrategyReset", {}
};

NFS_COPY_RDATA(0x008B1784)
const Rdata_008B1784 NFS_COPY_NAME(rdata_008B1784) = "Outcome_OutcomeFail";

NFS_COPY_RDATA(0x008B1798)
const Rdata_008B1798 NFS_COPY_NAME(rdata_008B1798) = {
    "Outcome_AnticipateSuccess", {}
};

NFS_COPY_RDATA(0x008B17B4)
const Rdata_008B17B4 NFS_COPY_NAME(rdata_008B17B4) = {
    "Outcome_AnticipateFail", {}
};

NFS_COPY_RDATA(0x008B17CC)
const Rdata_008B17CC NFS_COPY_NAME(rdata_008B17CC) =
    "RollingStrategy_StrategyExecute";

NFS_COPY_RDATA(0x008B17EC)
const Rdata_008B17EC NFS_COPY_NAME(rdata_008B17EC) = {
    "RollingStrategy_CallToPositionRem", {}
};

NFS_COPY_RDATA(0x008B18DC)
const Rdata_008B18DC NFS_COPY_NAME(rdata_008B18DC) = {
    "StaticRoadblock_CallForRB_sub", {}
};

NFS_COPY_RDATA(0x008B18FC)
const Rdata_008B18FC NFS_COPY_NAME(rdata_008B18FC) = {
    "StaticRoadblock_RBAverted", {}
};

NFS_COPY_RDATA(0x008B1918)
const Rdata_008B1918 NFS_COPY_NAME(rdata_008B1918) = {
    "StaticRoadblock_RBEngage", {}
};

NFS_COPY_RDATA(0x008B1950)
const Rdata_008B1950 NFS_COPY_NAME(rdata_008B1950) = {
    "StaticRoadblock_PursuitApproaching", {}
};

NFS_COPY_RDATA(0x008B1A1C)
const Rdata_008B1A1C NFS_COPY_NAME(rdata_008B1A1C) = "Backup_DispBackupUpdate";

NFS_COPY_RDATA(0x008B1A34)
const Rdata_008B1A34 NFS_COPY_NAME(rdata_008B1A34) = {
    "Backup_NegativeBUReply", {}
};

NFS_COPY_RDATA(0x008B1A8C)
const Rdata_008B1A8C NFS_COPY_NAME(rdata_008B1A8C) = {
    "Backup_CallForSwarming", {}
};

NFS_COPY_RDATA(0x008B1ABC)
const Rdata_008B1ABC NFS_COPY_NAME(rdata_008B1ABC) = {"Backup_UnitBUReply", {}};

NFS_COPY_RDATA(0x008B1B2C)
const Rdata_008B1B2C NFS_COPY_NAME(rdata_008B1B2C) = {"Setup_Bullhorn", {}};

NFS_COPY_RDATA(0x008B1B3C)
const Rdata_008B1B3C NFS_COPY_NAME(rdata_008B1B3C) = {
    "Setup_BullhornPrefix", {}
};

NFS_COPY_RDATA(0x008B1B80)
const Rdata_008B1B80 NFS_COPY_NAME(rdata_008B1B80) = "Setup_DispCustPaint";

NFS_COPY_RDATA(0x008B1BAC)
const Rdata_008B1BAC NFS_COPY_NAME(rdata_008B1BAC) = {
    "Setup_DispVehDescripVinyls", {}
};

NFS_COPY_RDATA(0x008B1BC8)
const Rdata_008B1BC8 NFS_COPY_NAME(rdata_008B1BC8) = {
    "Setup_DispVehDescrip", {}
};

NFS_COPY_RDATA(0x008B1BF8)
const Rdata_008B1BF8 NFS_COPY_NAME(rdata_008B1BF8) = "Setup_VehicleReport";

NFS_COPY_RDATA(0x008B1C20)
const Rdata_008B1C20 NFS_COPY_NAME(rdata_008B1C20) = {
    "Setup_SuspectConfirmed", {}
};

NFS_COPY_RDATA(0x008B1C38)
const Rdata_008B1C38 NFS_COPY_NAME(rdata_008B1C38) = {"Setup_InitPursuit", {}};

NFS_COPY_RDATA(0x008B1C88)
const Rdata_008B1C88 NFS_COPY_NAME(rdata_008B1C88) = {"Setup_SpotterReply", {}};

NFS_COPY_RDATA(0x008B1C9C)
const Rdata_008B1C9C NFS_COPY_NAME(rdata_008B1C9C) = "Setup_SpotterWanted";

NFS_COPY_RDATA(0x008B1CB0)
const Rdata_008B1CB0 NFS_COPY_NAME(rdata_008B1CB0) = {"Setup_Spotter", {}};

NFS_COPY_CODE(4204800);
NFS_COPY_CODE(4204832);
NFS_COPY_CODE(4220416);
NFS_COPY_CODE(4220432);
NFS_COPY_CODE(4220464);
NFS_COPY_CODE(4220496);
NFS_COPY_CODE(4259264);
NFS_COPY_CODE(4259280);
NFS_COPY_CODE(4259296);
NFS_COPY_CODE(7250656);
NFS_COPY_CODE(7250672);
NFS_COPY_CODE(7250720);
NFS_COPY_CODE(7250736);
NFS_COPY_CODE(7250832);
NFS_COPY_CODE(7250944);
NFS_COPY_CODE(7250960);
NFS_COPY_CODE(7251024);
NFS_COPY_CODE(7251760);
NFS_COPY_CODE(7251776);
NFS_COPY_CODE(7252320);
NFS_COPY_CODE(7271456);
NFS_COPY_CODE(7295376);
NFS_COPY_CODE(7295472);
NFS_COPY_CODE(7297232);
NFS_COPY_CODE(7303392);
NFS_COPY_CODE(7303456);
NFS_COPY_CODE(7304256);
NFS_COPY_CODE(7304432);
NFS_COPY_CODE(7304480);
NFS_COPY_CODE(7324208);
NFS_COPY_CODE(7325984);
NFS_COPY_CODE(7328128);
NFS_COPY_CODE(7328144);
NFS_COPY_CODE(7328160);
NFS_COPY_CODE(7328176);
NFS_COPY_CODE(7328208);
NFS_COPY_CODE(7328240);
NFS_COPY_CODE(7328256);
NFS_COPY_CODE(7328272);
NFS_COPY_CODE(7328288);
NFS_COPY_CODE(7328304);
NFS_COPY_CODE(7328320);
NFS_COPY_CODE(7328336);
NFS_COPY_CODE(7328352);
NFS_COPY_CODE(7328368);
NFS_COPY_CODE(7329264);

// NIS activity interface tables and the adjacent constant fields.
NFS_COPY_RDATA(0x008B0D60)
const Rdata_008B0D60 NFS_COPY_NAME(rdata_008B0D60) = {
    {
        &nfs_code_7328352, &nfs_code_7328240, &nfs_code_7295376,
        &nfs_code_7250720, &nfs_code_7328336, &nfs_code_7303456,
        &nfs_code_7328320, &nfs_code_7325984, &nfs_code_7303392,
        &nfs_code_7250736, &nfs_code_7250832, &nfs_code_7250944,
        &nfs_code_7271456, &nfs_code_7250960, &nfs_code_7251024,
        &nfs_code_7328128, &nfs_code_7295472, &nfs_code_7252320,
        &nfs_code_7251760, &nfs_code_7251776, &nfs_code_7328144,
        &nfs_code_7328160, &nfs_code_7328176, &nfs_code_7304432,
        &nfs_code_7250656, &nfs_code_7250672, &nfs_code_7328368,
        reinterpret_cast<NfsCodePtr>(&::nfs::nis::NISActivity::PulsePlayback),
        reinterpret_cast<NfsCodePtr>(&::nfs::nis::NISActivity::NamePlayback), &nfs_code_7304256,
        &nfs_code_7328208, &nfs_code_7328256, &nfs_code_7328304,
        &nfs_code_4259264, &nfs_code_4259280, &nfs_code_4220464,
        &nfs_code_4204832, &nfs_code_7324208, &nfs_code_4259296,
        &nfs_code_7328288, &nfs_code_7304480, &nfs_code_4204800,
        &nfs_code_4220432, &nfs_code_4220496, &nfs_code_7328272,
        &nfs_code_7297232, &nfs_code_7329264, &nfs_code_4220416
    },
    {
        0x40490fdbu, 0x40c90fdbu, 0x3e22f983u, 0x358637bdu, 0x40490fdbu,
        0x43000000u, 0x457a0000u, 0x41f00000u, 0x42c80000u, 0x43fa0000u,
        0x447a0000u, 0x41f00000u
    }
};

// Career intro sequence names.
NFS_COPY_RDATA(0x00898A64)
const Rdata_00898A64 NFS_COPY_NAME(rdata_00898A64) = {"IntroNisDD", {}};

NFS_COPY_RDATA(0x00898A7C)
const Rdata_00898A7C NFS_COPY_NAME(rdata_00898A7C) = {"IntroNis10", {}};

NFS_COPY_RDATA(0x00898A54)
const Rdata_00898A54 NFS_COPY_NAME(introNisEndSoundName) = {
    "IntroNisDDEnd", {}, 0x00
};
NFS_COPY_ALIAS(rdata_00898A54, introNisEndSoundName, 0);

}  // namespace nfs::copy

namespace nfs::nis {

NFS_COPY_RDATA(0x00893724)
const NumberedActorNames NFS_COPY_NAME(nis_scene_actor_names) = {
    "car%d", "cop%d", "cop1",
};
NFS_COPY_ALIAS(rdata_00893724, nis_scene_actor_names, 0x0);
NFS_COPY_ALIAS(rdata_0089372C, nis_scene_actor_names, 0x8);
NFS_COPY_ALIAS(rdata_00893734, nis_scene_actor_names, 0x10);

NFS_COPY_RDATA(0x00893980)
const ArrestLineNames NFS_COPY_NAME(nis_arrest_line_names) = {
    "ArrestF07b", "ArrestF06b", "ArrestM19b", "ArrestM06b", "ArrestF07",
    "ArrestF06", "ArrestM19", "ArrestM06", "ArrestF14b", "ArrestM14b",
    "ArrestM07b", "ArrestF14", "ArrestM14", "ArrestM07", "ArrestF23b",
    "ArrestM04b", "ArrestF23", "ArrestM04", "ArrestF18b", "ArrestF02b",
    "ArrestM16b", "ArrestM01b", "ArrestF18", "ArrestF02", "ArrestM16",
    "ArrestM01",
};
NFS_COPY_ALIAS(rdata_00893980, nis_arrest_line_names, 0x0);
NFS_COPY_ALIAS(rdata_0089398C, nis_arrest_line_names, 0xC);
NFS_COPY_ALIAS(rdata_00893998, nis_arrest_line_names, 0x18);
NFS_COPY_ALIAS(rdata_008939A4, nis_arrest_line_names, 0x24);
NFS_COPY_ALIAS(rdata_008939B0, nis_arrest_line_names, 0x30);
NFS_COPY_ALIAS(rdata_008939BC, nis_arrest_line_names, 0x3C);
NFS_COPY_ALIAS(rdata_008939C8, nis_arrest_line_names, 0x48);
NFS_COPY_ALIAS(rdata_008939D4, nis_arrest_line_names, 0x54);
NFS_COPY_ALIAS(rdata_008939E0, nis_arrest_line_names, 0x60);
NFS_COPY_ALIAS(rdata_008939EC, nis_arrest_line_names, 0x6C);
NFS_COPY_ALIAS(rdata_008939F8, nis_arrest_line_names, 0x78);
NFS_COPY_ALIAS(rdata_00893A04, nis_arrest_line_names, 0x84);
NFS_COPY_ALIAS(rdata_00893A10, nis_arrest_line_names, 0x90);
NFS_COPY_ALIAS(rdata_00893A1C, nis_arrest_line_names, 0x9C);
NFS_COPY_ALIAS(rdata_00893A28, nis_arrest_line_names, 0xA8);
NFS_COPY_ALIAS(rdata_00893A34, nis_arrest_line_names, 0xB4);
NFS_COPY_ALIAS(rdata_00893A40, nis_arrest_line_names, 0xC0);
NFS_COPY_ALIAS(rdata_00893A4C, nis_arrest_line_names, 0xCC);
NFS_COPY_ALIAS(rdata_00893A58, nis_arrest_line_names, 0xD8);
NFS_COPY_ALIAS(rdata_00893A64, nis_arrest_line_names, 0xE4);
NFS_COPY_ALIAS(rdata_00893A70, nis_arrest_line_names, 0xF0);
NFS_COPY_ALIAS(rdata_00893A7C, nis_arrest_line_names, 0xFC);
NFS_COPY_ALIAS(rdata_00893A88, nis_arrest_line_names, 0x108);
NFS_COPY_ALIAS(rdata_00893A94, nis_arrest_line_names, 0x114);
NFS_COPY_ALIAS(rdata_00893AA0, nis_arrest_line_names, 0x120);
NFS_COPY_ALIAS(rdata_00893AAC, nis_arrest_line_names, 0x12C);

}  // namespace nfs::nis
