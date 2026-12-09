#include "core/original_data/shared/camera_support_tables.h"
#include "game/message/names/shared_message_keys.h"
#include "game/message/original_data/split_record_addresses.h"
#include "core/original.h"
#include "core/hook.h"
#include "game/message/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "platform/native_frame_unwind.h"

// Native message kinds and physics parameter names.
// All 74 entries retain the original byte guard read, native FS registration,
// cold/warm out-write, cleanup action and EH handler. Ordinary cdecl arguments
// and unique function names remain available to callers in their separate TUs.
// Machine/source equivalence and exception dispatch must be verified on the
// linked cut; MSVC throwing and TLS allocation fallback require separate proof.

namespace nfs::message {

// Original 116-byte guard body plus its 14-byte cleanup and 10-byte EH entry.
// Ordinary cdecl out-pointer functions; no incoming GP register argument.
#define NFS_NATIVE_HASH_GUARD(GUARD, CACHE, TEXT, ACTION, HANDLER, INFO) \
asm volatile( \
".intel_syntax noprefix\n\t" \
".byte 0x64,0xa1,0x00,0x00,0x00,0x00\n\t" \
".byte 0x8a,0x0d\n\t" \
".long " GUARD "\n\t" \
".byte 0x6a,0xff\n\t" \
".byte 0x68\n\t" \
".long " NFS_ASM_CODE(HANDLER) "\n\t" \
".byte 0x50\n\t" \
".byte 0xb8,0x01,0x00,0x00,0x00\n\t" \
".byte 0x84,0xc8\n\t" \
".byte 0x64,0x89,0x25,0x00,0x00,0x00,0x00\n\t" \
"jne .L_native_kind_warm_%=\n\t" \
".byte 0x09,0x05\n\t" \
".long " GUARD "\n\t" \
".byte 0x68\n\t" \
".long " TEXT "\n\t" \
".byte 0xc7,0x44,0x24,0x0c,0x00,0x00,0x00,0x00\n\t" \
"call " NFS_ASM_CODE(6079040) "\n\t" \
".byte 0x8b,0x4c,0x24,0x14\n\t" \
".byte 0xa3\n\t" \
".long " CACHE "\n\t" \
".byte 0x89,0x01\n\t" \
".byte 0x83,0xc4,0x04\n\t" \
".byte 0x8b,0xc1\n\t" \
".byte 0x8b,0x0c,0x24\n\t" \
".byte 0x64,0x89,0x0d,0x00,0x00,0x00,0x00\n\t" \
".byte 0x83,0xc4,0x0c\n\t" \
".byte 0xc3\n\t" \
".L_native_kind_warm_%=:\n\t" \
".byte 0x8b,0x0d\n\t" \
".long " CACHE "\n\t" \
".byte 0x8b,0x44,0x24,0x10\n\t" \
".byte 0x89,0x08\n\t" \
".byte 0x8b,0x0c,0x24\n\t" \
".byte 0x64,0x89,0x0d,0x00,0x00,0x00,0x00\n\t" \
".byte 0x83,0xc4,0x0c\n\t" \
".byte 0xc3\n\t" \
NFS_ASM_ENTRY(ACTION) \
".byte 0xa1\n\t" \
".long " GUARD "\n\t" \
".byte 0x83,0xe0,0xfe\n\t" \
".byte 0xa3\n\t" \
".long " GUARD "\n\t" \
".byte 0xc3\n\t" \
NFS_ASM_ENTRY(HANDLER) \
".byte 0xb8\n\t" \
".long " INFO "\n\t" \
"jmp " NFS_ENTER_CXX_EXCEPTION_FRAME_SYMBOL "\n\t" \
".att_syntax prefix" \
: \
: \
: "eax", "ecx", "edx", "cc", "memory"); \
__builtin_unreachable();

// 0x00469B10  "MGamePlayMoment"
__attribute__((naked)) unsigned* MGamePlayMoment__GetKind([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_GUARD(NFS_ASM_AT(bss_00911218, +0x0, 0x00911218), NFS_ASM_AT(bss_00911214, +0x0, 0x00911214), NFS_ASM_AT(gameplayMomentEventToken, +0x0, 0x00894ae8), 8822992, 8823006, NFS_ASM_AT(rdata_008CC038, +0x0, 0x008cc038));
}
// 0x00469C50  "MICECameraFinished"
__attribute__((naked)) unsigned* MICECameraFinished__GetKind([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_GUARD(NFS_ASM_AT(bss_00911220, +0x0, 0x00911220), NFS_ASM_AT(bss_0091121C, +0x0, 0x0091121c), NFS_ASM_AT(rdata_00894AF8, +0x0, 0x00894af8), 8823024, 8823038, NFS_ASM_AT(rdata_008CC05C, +0x0, 0x008cc05c));
}
// 0x00469D20  "MMiscSound"
__attribute__((naked)) unsigned* MMiscSound__GetKind([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_GUARD(NFS_ASM_AT(bss_00911228, +0x0, 0x00911228), NFS_ASM_AT(bss_00911224, +0x0, 0x00911224), NFS_ASM_AT(rdata_00894B0C, +0x0, 0x00894b0c), 8823056, 8823070, NFS_ASM_AT(rdata_008CC080, +0x0, 0x008cc080));
}
// 0x0046A5B0  "MJumpCut"
__attribute__((naked)) unsigned* MJumpCut__GetKind([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_GUARD(NFS_ASM_AT(bss_00911230, +0x0, 0x00911230), NFS_ASM_AT(bss_0091122C, +0x0, 0x0091122c), NFS_ASM_AT(rdata_00894B2C, +0x0, 0x00894b2c), 8823088, 8823102, NFS_ASM_AT(rdata_008CC0A4, +0x0, 0x008cc0a4));
}
// 0x004AE2C0  "MNotifyMusicFlow"
__attribute__((naked)) unsigned* MNotifyMusicFlow__GetKind([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_GUARD(NFS_ASM_AT(bss_00913BF0, +0x0, 0x00913bf0), NFS_ASM_AT(bss_00913BEC, +0x0, 0x00913bec), NFS_ASM_AT(rdata_00896814, +0x0, 0x00896814), 8827312, 8827326, NFS_ASM_AT(rdata_008CD04C, +0x0, 0x008cd04c));
}
// 0x004B0E60  "MAIEngineRev"
__attribute__((naked)) unsigned* MAIEngineRev__GetKind([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_GUARD(NFS_ASM_AT(bss_00913C20, +0x0, 0x00913c20), NFS_ASM_AT(bss_00913C1C, +0x0, 0x00913c1c), NFS_ASM_AT(rdata_00896AD4, +0x0, 0x00896ad4), 8827744, 8827758, NFS_ASM_AT(rdata_008CD200, +0x0, 0x008cd200));
}
// 0x004B39C0  "MNotifyVehicleDestroyed"
__attribute__((naked)) unsigned* MNotifyVehicleDestroyed__GetKind([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_GUARD(NFS_ASM_AT(bss_00913C28, +0x0, 0x00913c28), NFS_ASM_AT(bss_00913C24, +0x0, 0x00913c24), NFS_ASM_AT(rdata_00896BC4, +0x0, 0x00896bc4), 8828128, 8828142, NFS_ASM_AT(rdata_008CD378, +0x0, 0x008cd378));
}
// 0x004B3A50  "MCountdownDone"
__attribute__((naked)) unsigned* MCountdownDone__GetKind([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_GUARD(NFS_ASM_AT(bss_00913C30, +0x0, 0x00913c30), NFS_ASM_AT(bss_00913C2C, +0x0, 0x00913c2c), NFS_ASM_AT(rdata_00896BDC, +0x0, 0x00896bdc), 8828160, 8828174, NFS_ASM_AT(rdata_008CD39C, +0x0, 0x008cd39c));
}
// 0x004B5880  "MPursuitBreaker"
__attribute__((naked)) unsigned* MPursuitBreaker__GetKind([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_GUARD(NFS_ASM_AT(bss_00913C38, +0x0, 0x00913c38), NFS_ASM_AT(bss_00913C34, +0x0, 0x00913c34), NFS_ASM_AT(rdata_00896DA8, +0x0, 0x00896da8), 8828416, 8828430, NFS_ASM_AT(rdata_008CD4C0, +0x0, 0x008cd4c0));
}
// 0x004D27B0  "MAudioReflection"
__attribute__((naked)) unsigned* MAudioReflection__GetKind([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_GUARD(NFS_ASM_AT(bss_00914AA4, +0x0, 0x00914aa4), NFS_ASM_AT(bss_00914AA0, +0x0, 0x00914aa0), NFS_ASM_AT(rdata_008983D4, +0x0, 0x008983d4), 8833280, 8833294, NFS_ASM_AT(rdata_008CE9D0, +0x0, 0x008ce9d0));
}
// 0x005107C0  "MNotifyRaceAbandoned"
__attribute__((naked)) unsigned* MNotifyRaceAbandoned__GetKind([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_GUARD(NFS_ASM_AT(bss_0091CC50, +0x0, 0x0091cc50), NFS_ASM_AT(bss_0091CC4C, +0x0, 0x0091cc4c), NFS_ASM_AT(rdata_0089B110, +0x0, 0x0089b110), 8839696, 8839710, NFS_ASM_AT(rdata_008D064C, +0x0, 0x008d064c));
}
// 0x00511740  "MFlowReadyForOutro"
__attribute__((naked)) unsigned* MFlowReadyForOutro__GetKind([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_GUARD(NFS_ASM_AT(bss_0091CC58, +0x0, 0x0091cc58), NFS_ASM_AT(bss_0091CC54, +0x0, 0x0091cc54), NFS_ASM_AT(rdata_0089B174, +0x0, 0x0089b174), 8839792, 8839806, NFS_ASM_AT(rdata_008D06B8, +0x0, 0x008d06b8));
}
// 0x00568F40  "MEnterSafeHouse"
__attribute__((naked)) unsigned* MEnterSafeHouse__GetKind([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_GUARD(NFS_ASM_AT(bss_0091DC74, +0x0, 0x0091dc74), NFS_ASM_AT(bss_0091DC70, +0x0, 0x0091dc70), NFS_ASM_AT(enterSafeHouseMessageName, +0x0, 0x008a0538), 8852592, 8852606, NFS_ASM_AT(rdata_008D33E4, +0x0, 0x008d33e4));
}
// 0x0056A9B0  "MNotifyMessageDone"
__attribute__((naked)) unsigned* MNotifyMessageDone__GetKind([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_GUARD(NFS_ASM_AT(bss_0091DC84, +0x0, 0x0091dc84), NFS_ASM_AT(bss_0091DC80, +0x0, 0x0091dc80), NFS_ASM_AT(rdata_008A0664, +0x0, 0x008a0664), 8852672, 8852686, NFS_ASM_AT(rdata_008D3434, +0x0, 0x008d3434));
}
// 0x0056B270  "MAcceptEnterCareerEvent"
__attribute__((naked)) unsigned* MAcceptEnterCareerEvent__GetKind([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_GUARD(NFS_ASM_AT(bss_0091DC90, +0x0, 0x0091dc90), NFS_ASM_AT(bss_0091DC8C, +0x0, 0x0091dc8c), NFS_ASM_AT(rdata_008A0688, +0x0, 0x008a0688), 8852704, 8852718, NFS_ASM_AT(rdata_008D3458, +0x0, 0x008d3458));
}
// 0x0056B340  "MDeclineEnterCareerEvent"
__attribute__((naked)) unsigned* MDeclineEnterCareerEvent__GetKind([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_GUARD(NFS_ASM_AT(bss_0091DC98, +0x0, 0x0091dc98), NFS_ASM_AT(bss_0091DC94, +0x0, 0x0091dc94), NFS_ASM_AT(rdata_008A06A0, +0x0, 0x008a06a0), 8852736, 8852750, NFS_ASM_AT(rdata_008D347C, +0x0, 0x008d347c));
}
// 0x0056B4F0  "MNotifyMovieFinished"
__attribute__((naked)) unsigned* MNotifyMovieFinished__GetKind([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_GUARD(NFS_ASM_AT(bss_0091DCA0, +0x0, 0x0091dca0), NFS_ASM_AT(bss_0091DC9C, +0x0, 0x0091dc9c), NFS_ASM_AT(rdata_008A06BC, +0x0, 0x008a06bc), 8852768, 8852782, NFS_ASM_AT(rdata_008D34A0, +0x0, 0x008d34a0));
}
// 0x005DB010  "MTriggerEnter"
__attribute__((naked)) unsigned* MTriggerEnter__GetKind([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_GUARD(NFS_ASM_AT(bss_0091E020, +0x0, 0x0091e020), NFS_ASM_AT(bss_0091E01C, +0x0, 0x0091e01c), NFS_ASM_AT(rdata_008A3844, +0x0, 0x008a3844), 8867120, 8867134, NFS_ASM_AT(rdata_008D7248, +0x0, 0x008d7248));
}
// 0x005DB0F0  "MTriggerExit"
__attribute__((naked)) unsigned* MTriggerExit__GetKind([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_GUARD(NFS_ASM_AT(bss_0091E028, +0x0, 0x0091e028), NFS_ASM_AT(bss_0091E024, +0x0, 0x0091e024), NFS_ASM_AT(rdata_008A3854, +0x0, 0x008a3854), 8867152, 8867166, NFS_ASM_AT(rdata_008D726C, +0x0, 0x008d726c));
}
// 0x005DB1D0  "MTriggerInside"
__attribute__((naked)) unsigned* MTriggerInside__GetKind([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_GUARD(NFS_ASM_AT(bss_0091E030, +0x0, 0x0091e030), NFS_ASM_AT(bss_0091E02C, +0x0, 0x0091e02c), NFS_ASM_AT(rdata_008A3864, +0x0, 0x008a3864), 8867184, 8867198, NFS_ASM_AT(rdata_008D7290, +0x0, 0x008d7290));
}
// 0x005DB6F0  "MStateEnter"
__attribute__((naked)) unsigned* MStateEnter__GetKind([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_GUARD(NFS_ASM_AT(bss_0091E03C, +0x0, 0x0091e03c), NFS_ASM_AT(bss_0091E038, +0x0, 0x0091e038), NFS_ASM_AT(rdata_008A3880, +0x0, 0x008a3880), 8867216, 8867230, NFS_ASM_AT(rdata_008D72B4, +0x0, 0x008d72b4));
}
// 0x005DB770  "MStateExit"
__attribute__((naked)) unsigned* MStateExit__GetKind([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_GUARD(NFS_ASM_AT(bss_0091E044, +0x0, 0x0091e044), NFS_ASM_AT(bss_0091E040, +0x0, 0x0091e040), NFS_ASM_AT(rdata_008A388C, +0x0, 0x008a388c), 8867248, 8867262, NFS_ASM_AT(rdata_008D72D8, +0x0, 0x008d72d8));
}
// 0x005DB8A0  "MNotifyRaceTime"
__attribute__((naked)) unsigned* MNotifyRaceTime__GetKind([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_GUARD(NFS_ASM_AT(bss_0091E04C, +0x0, 0x0091e04c), NFS_ASM_AT(bss_0091E048, +0x0, 0x0091e048), NFS_ASM_AT(rdata_008A3898, +0x0, 0x008a3898), 8867280, 8867294, NFS_ASM_AT(rdata_008D72FC, +0x0, 0x008d72fc));
}
// 0x005DB990  "MNotifyRaceTimeSecTick"
__attribute__((naked)) unsigned* MNotifyRaceTimeSecTick__GetKind([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_GUARD(NFS_ASM_AT(bss_0091E054, +0x0, 0x0091e054), NFS_ASM_AT(bss_0091E050, +0x0, 0x0091e050), NFS_ASM_AT(rdata_008A38A8, +0x0, 0x008a38a8), 8867312, 8867326, NFS_ASM_AT(rdata_008D7320, +0x0, 0x008d7320));
}
// 0x005DBA70  "MNotifyRaceTimeExpired"
__attribute__((naked)) unsigned* MNotifyRaceTimeExpired__GetKind([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_GUARD(NFS_ASM_AT(bss_0091E05C, +0x0, 0x0091e05c), NFS_ASM_AT(bss_0091E058, +0x0, 0x0091e058), NFS_ASM_AT(rdata_008A38C0, +0x0, 0x008a38c0), 8867344, 8867358, NFS_ASM_AT(rdata_008D7344, +0x0, 0x008d7344));
}
// 0x005DBB40  "MLoadingComplete"
__attribute__((naked)) unsigned* MLoadingComplete__GetKind([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_GUARD(NFS_ASM_AT(bss_0091E064, +0x0, 0x0091e064), NFS_ASM_AT(bss_0091E060, +0x0, 0x0091e060), NFS_ASM_AT(rdata_008A38D8, +0x0, 0x008a38d8), 8867376, 8867390, NFS_ASM_AT(rdata_008D7368, +0x0, 0x008d7368));
}
// 0x005DD5F0  "MNotifyMilestoneProgress"
__attribute__((naked)) unsigned* MNotifyMilestoneProgress__GetKind([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_GUARD(NFS_ASM_AT(bss_0091E080, +0x0, 0x0091e080), NFS_ASM_AT(bss_0091E07C, +0x0, 0x0091e07c), NFS_ASM_AT(rdata_008A393C, +0x0, 0x008a393c), 8867408, 8867422, NFS_ASM_AT(rdata_008D738C, +0x0, 0x008d738c));
}
// 0x005DD6D0  "MEnteringGameplay"
__attribute__((naked)) unsigned* MEnteringGameplay__GetKind([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_GUARD(NFS_ASM_AT(bss_0091E088, +0x0, 0x0091e088), NFS_ASM_AT(bss_0091E084, +0x0, 0x0091e084), NFS_ASM_AT(rdata_008A3958, +0x0, 0x008a3958), 8867440, 8867454, NFS_ASM_AT(rdata_008D73B0, +0x0, 0x008d73b0));
}
// 0x005DDDC0  "MNotifyTimer"
__attribute__((naked)) unsigned* MNotifyTimer__GetKind([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_GUARD(NFS_ASM_AT(bss_0091E090, +0x0, 0x0091e090), NFS_ASM_AT(bss_0091E08C, +0x0, 0x0091e08c), NFS_ASM_AT(rdata_008A396C, +0x0, 0x008a396c), 8867504, 8867518, NFS_ASM_AT(rdata_008D73F8, +0x0, 0x008d73f8));
}
// 0x005DE370  "MNotifyMilestoneReached"
__attribute__((naked)) unsigned* MNotifyMilestoneReached__GetKind([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_GUARD(NFS_ASM_AT(bss_0091E098, +0x0, 0x0091e098), NFS_ASM_AT(bss_0091E094, +0x0, 0x0091e094), NFS_ASM_AT(rdata_008A3990, +0x0, 0x008a3990), 8867536, 8867550, NFS_ASM_AT(rdata_008D741C, +0x0, 0x008d741c));
}
// 0x00604270  "MNISComplete"
__attribute__((naked)) unsigned* MNISComplete__GetKind([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_GUARD(NFS_ASM_AT(bss_0091E0EC, +0x0, 0x0091e0ec), NFS_ASM_AT(bss_0091E0E8, +0x0, 0x0091e0e8), NFS_ASM_AT(rdata_008A3D30, +0x0, 0x008a3d30), 8872880, 8872894, NFS_ASM_AT(rdata_008D8ECC, +0x0, 0x008d8ecc));
}
// 0x00604350  "MNotifySpeedTrap"
__attribute__((naked)) unsigned* MNotifySpeedTrap__GetKind([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_GUARD(NFS_ASM_AT(bss_0091E0F4, +0x0, 0x0091e0f4), NFS_ASM_AT(bss_0091E0F0, +0x0, 0x0091e0f0), NFS_ASM_AT(rdata_008A3D40, +0x0, 0x008a3d40), 8872912, 8872926, NFS_ASM_AT(rdata_008D8EF0, +0x0, 0x008d8ef0));
}
// 0x00604440  "MNotifyRacePlacement"
__attribute__((naked)) unsigned* MNotifyRacePlacement__GetKind([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_GUARD(NFS_ASM_AT(bss_0091E0FC, +0x0, 0x0091e0fc), NFS_ASM_AT(bss_0091E0F8, +0x0, 0x0091e0f8), NFS_ASM_AT(rdata_008A3D54, +0x0, 0x008a3d54), 8872944, 8872958, NFS_ASM_AT(rdata_008D8F14, +0x0, 0x008d8f14));
}
// 0x00604530  "MNotifyKnockedOut"
__attribute__((naked)) unsigned* MNotifyKnockedOut__GetKind([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_GUARD(NFS_ASM_AT(bss_0091E104, +0x0, 0x0091e104), NFS_ASM_AT(bss_0091E100, +0x0, 0x0091e100), NFS_ASM_AT(rdata_008A3D6C, +0x0, 0x008a3d6c), 8872976, 8872990, NFS_ASM_AT(rdata_008D8F38, +0x0, 0x008d8f38));
}
// 0x006046C0  "MNotifyChallengePassed"
__attribute__((naked)) unsigned* MNotifyChallengePassed__GetKind([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_GUARD(NFS_ASM_AT(bss_0091E124, +0x0, 0x0091e124), NFS_ASM_AT(bss_0091E120, +0x0, 0x0091e120), NFS_ASM_AT(rdata_008A3D80, +0x0, 0x008a3d80), 8873008, 8873022, NFS_ASM_AT(rdata_008D8F5C, +0x0, 0x008d8f5c));
}
// 0x006047A0  "MNotifyFinished"
__attribute__((naked)) unsigned* MNotifyFinished__GetKind([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_GUARD(NFS_ASM_AT(bss_0091E12C, +0x0, 0x0091e12c), NFS_ASM_AT(bss_0091E128, +0x0, 0x0091e128), NFS_ASM_AT(rdata_008A3D98, +0x0, 0x008a3d98), 8873040, 8873054, NFS_ASM_AT(rdata_008D8F80, +0x0, 0x008d8f80));
}
// 0x00620FF0  "SmackableParams"
__attribute__((naked)) unsigned* SmackableParams_TypeName([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_GUARD(NFS_ASM_AT(bss_0092048C, +0x0, 0x0092048c), NFS_ASM_AT(bss_00920488, +0x0, 0x00920488), NFS_ASM_AT(rdata_008A6930, +0x0, 0x008a6930), 8875008, 8875022, NFS_ASM_AT(rdata_008D99E0, +0x0, 0x008d99e0));
}
// 0x00621A00  "MNotifyEngineBlown"
__attribute__((naked)) unsigned* MNotifyEngineBlown__GetKind([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_GUARD(NFS_ASM_AT(bss_00920494, +0x0, 0x00920494), NFS_ASM_AT(bss_00920490, +0x0, 0x00920490), NFS_ASM_AT(rdata_008A6B24, +0x0, 0x008a6b24), 8875488, 8875502, NFS_ASM_AT(rdata_008D9BE0, +0x0, 0x008d9be0));
}
// 0x00621AD0  "MEnterRaceOverFlow"
__attribute__((naked)) unsigned* MEnterRaceOverFlow__GetKind([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_GUARD(NFS_ASM_AT(bss_0092049C, +0x0, 0x0092049c), NFS_ASM_AT(bss_00920498, +0x0, 0x00920498), NFS_ASM_AT(rdata_008A6B38, +0x0, 0x008a6b38), 8875520, 8875534, NFS_ASM_AT(rdata_008D9C04, +0x0, 0x008d9c04));
}
// 0x006244C0  "ExplosionParams"
__attribute__((naked)) unsigned* ExplosionParams_TypeName([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_GUARD(NFS_ASM_AT(bss_009204C0, +0x0, 0x009204c0), NFS_ASM_AT(bss_009204BC, +0x0, 0x009204bc), NFS_ASM_AT(rdata_008A729C, +0x0, 0x008a729c), 8876848, 8876862, NFS_ASM_AT(rdata_008DA154, +0x0, 0x008da154));
}
// 0x00624A40  "MRestartRace"
__attribute__((naked)) unsigned* MRestartRace__GetKind([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_GUARD(NFS_ASM_AT(bss_009204CC, +0x0, 0x009204cc), NFS_ASM_AT(bss_009204C8, +0x0, 0x009204c8), NFS_ASM_AT(rdata_008A73A8, +0x0, 0x008a73a8), 8877104, 8877118, NFS_ASM_AT(rdata_008DA274, +0x0, 0x008da274));
}
// 0x006251E0  "MEnterFreeRoam"
__attribute__((naked)) unsigned* MEnterFreeRoam__GetKind([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_GUARD(NFS_ASM_AT(bss_009204D8, +0x0, 0x009204d8), NFS_ASM_AT(bss_009204D4, +0x0, 0x009204d4), NFS_ASM_AT(rdata_008A7534, +0x0, 0x008a7534), 8877360, 8877374, NFS_ASM_AT(rdata_008DA394, +0x0, 0x008da394));
}
// 0x00625C90  "MEnterPostRaceFlow"
__attribute__((naked)) unsigned* MEnterPostRaceFlow__GetKind([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_GUARD(NFS_ASM_AT(bss_00920500, +0x0, 0x00920500), NFS_ASM_AT(bss_009204FC, +0x0, 0x009204fc), NFS_ASM_AT(rdata_008A7770, +0x0, 0x008a7770), 8877616, 8877630, NFS_ASM_AT(rdata_008DA4B4, +0x0, 0x008da4b4));
}
// 0x00625E60  "MNotifyCellCallComplete"
__attribute__((naked)) unsigned* MNotifyCellCallComplete__GetKind([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_GUARD(NFS_ASM_AT(bss_00920524, +0x0, 0x00920524), NFS_ASM_AT(bss_00920520, +0x0, 0x00920520), NFS_ASM_AT(rdata_008A77B8, +0x0, 0x008a77b8), 8877648, 8877662, NFS_ASM_AT(rdata_008DA4D8, +0x0, 0x008da4d8));
}
// 0x00625EF0  "MNotifyCellCallStarted"
__attribute__((naked)) unsigned* MNotifyCellCallStarted__GetKind([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_GUARD(NFS_ASM_AT(bss_0092052C, +0x0, 0x0092052c), NFS_ASM_AT(bss_00920528, +0x0, 0x00920528), NFS_ASM_AT(rdata_008A77D0, +0x0, 0x008a77d0), 8877680, 8877694, NFS_ASM_AT(rdata_008DA4FC, +0x0, 0x008da4fc));
}
// 0x006260E0  "MNotifyOnlineRaceOver"
__attribute__((naked)) unsigned* MNotifyOnlineRaceOver__GetKind([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_GUARD(NFS_ASM_AT(bss_0092054C, +0x0, 0x0092054c), NFS_ASM_AT(bss_00920548, +0x0, 0x00920548), NFS_ASM_AT(rdata_008A7820, +0x0, 0x008a7820), 8877712, 8877726, NFS_ASM_AT(rdata_008DA520, +0x0, 0x008da520));
}
// 0x00626280  "MNotifySimTick"
__attribute__((naked)) unsigned* MNotifySimTick__GetKind([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_GUARD(NFS_ASM_AT(bss_00920570, +0x0, 0x00920570), NFS_ASM_AT(bss_0092056C, +0x0, 0x0092056c), NFS_ASM_AT(rdata_008A7874, +0x0, 0x008a7874), 8877744, 8877758, NFS_ASM_AT(rdata_008DA544, +0x0, 0x008da544));
}
// 0x00626350  "MNotifySpeechStatus"
__attribute__((naked)) unsigned* MNotifySpeechStatus__GetKind([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_GUARD(NFS_ASM_AT(bss_00920578, +0x0, 0x00920578), NFS_ASM_AT(bss_00920574, +0x0, 0x00920574), NFS_ASM_AT(rdata_008A7898, +0x0, 0x008a7898), 8877776, 8877790, NFS_ASM_AT(rdata_008DA568, +0x0, 0x008da568));
}
// 0x00626480  "MPlayerEnterPursuit"
__attribute__((naked)) unsigned* MPlayerEnterPursuit__GetKind([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_GUARD(NFS_ASM_AT(bss_00920590, +0x0, 0x00920590), NFS_ASM_AT(bss_0092058C, +0x0, 0x0092058c), NFS_ASM_AT(rdata_008A78D4, +0x0, 0x008a78d4), 8877808, 8877822, NFS_ASM_AT(rdata_008DA58C, +0x0, 0x008da58c));
}
// 0x00626550  "MPursuitOver"
__attribute__((naked)) unsigned* MPursuitOver__GetKind([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_GUARD(NFS_ASM_AT(bss_0092059C, +0x0, 0x0092059c), NFS_ASM_AT(bss_00920598, +0x0, 0x00920598), NFS_ASM_AT(rdata_008A78F8, +0x0, 0x008a78f8), 8877840, 8877854, NFS_ASM_AT(rdata_008DA5B0, +0x0, 0x008da5b0));
}
// 0x006265D0  "MQuitToFrontEnd"
__attribute__((naked)) unsigned* MQuitToFrontEnd__GetKind([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_GUARD(NFS_ASM_AT(bss_009205A4, +0x0, 0x009205a4), NFS_ASM_AT(bss_009205A0, +0x0, 0x009205a0), NFS_ASM_AT(rdata_008A7908, +0x0, 0x008a7908), 8877872, 8877886, NFS_ASM_AT(rdata_008DA5D4, +0x0, 0x008da5d4));
}
// 0x00626720  "MSpawnCop"
__attribute__((naked)) unsigned* MSpawnCop__GetKind([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_GUARD(NFS_ASM_AT(bss_009205B8, +0x0, 0x009205b8), NFS_ASM_AT(bss_009205B4, +0x0, 0x009205b4), NFS_ASM_AT(rdata_008A7938, +0x0, 0x008a7938), 8877904, 8877918, NFS_ASM_AT(rdata_008DA5F8, +0x0, 0x008da5f8));
}
// 0x00626850  "MSpawnTraffic"
__attribute__((naked)) unsigned* MSpawnTraffic__GetKind([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_GUARD(NFS_ASM_AT(spawnTrafficMessageType, +0x0, 0x009205c0), NFS_ASM_AT(bss_009205BC, +0x0, 0x009205bc), NFS_ASM_AT(rdata_008A7974, +0x0, 0x008a7974), 8877936, 8877950, NFS_ASM_AT(rdata_008DA61C, +0x0, 0x008da61c));
}
// 0x006685D0  "AIParams"
__attribute__((naked)) unsigned* Id_AIParams([[maybe_unused]] unsigned* out) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        // 0x006685D0: mov eax, dword ptr fs:[0]
        ".byte 0x64,0xa1,0x00,0x00,0x00,0x00\n\t"
        // 0x006685D6: mov cl, byte ptr [0x92c6a0]
        ".byte 0x8a,0x0d\n\t"
        ".long " NFS_ASM_AT(bss_0092C6A0, +0x0, 0x0092c6a0) "\n\t"
        // 0x006685DC: push -1
        ".byte 0x6a,0xff\n\t"
        // 0x006685DE: push 0x87a47e
        ".byte 0x68\n\t"
        ".long " NFS_ASM_CODE(8889470) "\n\t"
        // 0x006685E3: push eax
        ".byte 0x50\n\t"
        // 0x006685E4: mov eax, 1
        ".byte 0xb8,0x01,0x00,0x00,0x00\n\t"
        // 0x006685E9: test al, cl
        ".byte 0x84,0xc8\n\t"
        // 0x006685EB: mov dword ptr fs:[0], esp
        ".byte 0x64,0x89,0x25,0x00,0x00,0x00,0x00\n\t"
        // 0x006685F2: jne 0x66862a
        "jne L_factory_006685d0_0066862a_%=\n\t"
        // 0x006685F4: or dword ptr [0x92c6a0], eax
        ".byte 0x09,0x05\n\t"
        ".long " NFS_ASM_AT(bss_0092C6A0, +0x0, 0x0092c6a0) "\n\t"
        // 0x006685FA: push 0x8a9418
        ".byte 0x68\n\t"
        ".long " NFS_ASM_AT(rdata_008A9418, +0x0, 0x008a9418) "\n\t"
        // 0x006685FF: mov dword ptr [esp + 0xc], 0
        ".byte 0xc7,0x44,0x24,0x0c,0x00,0x00,0x00,0x00\n\t"
        // 0x00668607: call 0x5cc240
        "call " NFS_ASM_CODE(6079040) "\n\t"
        // 0x0066860C: mov ecx, dword ptr [esp + 0x14]
        ".byte 0x8b,0x4c,0x24,0x14\n\t"
        // 0x00668610: mov dword ptr [0x92c69c], eax
        ".byte 0xa3\n\t"
        ".long " NFS_ASM_AT(bss_0092C69C, +0x0, 0x0092c69c) "\n\t"
        // 0x00668615: mov dword ptr [ecx], eax
        ".byte 0x89,0x01\n\t"
        // 0x00668617: add esp, 4
        ".byte 0x83,0xc4,0x04\n\t"
        // 0x0066861A: mov eax, ecx
        ".byte 0x8b,0xc1\n\t"
        // 0x0066861C: mov ecx, dword ptr [esp]
        ".byte 0x8b,0x0c,0x24\n\t"
        // 0x0066861F: mov dword ptr fs:[0], ecx
        ".byte 0x64,0x89,0x0d,0x00,0x00,0x00,0x00\n\t"
        // 0x00668626: add esp, 0xc
        ".byte 0x83,0xc4,0x0c\n\t"
        // 0x00668629: ret
        ".byte 0xc3\n\t"
        "L_factory_006685d0_0066862a_%=:\n\t"
        // 0x0066862A: mov ecx, dword ptr [0x92c69c]
        ".byte 0x8b,0x0d\n\t"
        ".long " NFS_ASM_AT(bss_0092C69C, +0x0, 0x0092c69c) "\n\t"
        // 0x00668630: mov eax, dword ptr [esp + 0x10]
        ".byte 0x8b,0x44,0x24,0x10\n\t"
        // 0x00668634: mov dword ptr [eax], ecx
        ".byte 0x89,0x08\n\t"
        // 0x00668636: mov ecx, dword ptr [esp]
        ".byte 0x8b,0x0c,0x24\n\t"
        // 0x00668639: mov dword ptr fs:[0], ecx
        ".byte 0x64,0x89,0x0d,0x00,0x00,0x00,0x00\n\t"
        // 0x00668640: add esp, 0xc
        ".byte 0x83,0xc4,0x0c\n\t"
        // 0x00668643: ret
        ".byte 0xc3\n\t"
        NFS_ASM_ENTRY(8889456)  // Guard cleanup; original action reads no incoming GP register.
        // 0x0087A470: mov eax, dword ptr [0x92c6a0]
        ".byte 0xa1\n\t"
        ".long " NFS_ASM_AT(bss_0092C6A0, +0x0, 0x0092c6a0) "\n\t"
        // 0x0087A475: and eax, 0xfffffffe
        ".byte 0x83,0xe0,0xfe\n\t"
        // 0x0087A478: mov dword ptr [0x92c6a0], eax
        ".byte 0xa3\n\t"
        ".long " NFS_ASM_AT(bss_0092C6A0, +0x0, 0x0092c6a0) "\n\t"
        // 0x0087A47D: ret
        ".byte 0xc3\n\t"
        NFS_ASM_ENTRY(8889470)  // EAX FuncInfo for original native EH handler.
        // 0x0087A47E: mov eax, 0x8dd90c
        ".byte 0xb8\n\t"
        ".long " NFS_ASM_AT(rdata_008DD90C, +0x0, 0x008dd90c) "\n\t"
        // 0x0087A483: jmp 0x7c4cd0
        "jmp " NFS_ENTER_CXX_EXCEPTION_FRAME_SYMBOL "\n\t"
        ".att_syntax prefix"
        :
        :
        : "eax", "ecx", "edx", "cc", "memory");
    __builtin_unreachable();
}
// 0x00668650  "RBComplexParams"
__attribute__((naked)) unsigned* RBComplexParams_TypeName([[maybe_unused]] unsigned* out) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        // 0x00668650: mov eax, dword ptr fs:[0]
        ".byte 0x64,0xa1,0x00,0x00,0x00,0x00\n\t"
        // 0x00668656: mov cl, byte ptr [0x92c6a8]
        ".byte 0x8a,0x0d\n\t"
        ".long " NFS_ASM_AT(bss_0092C6A8, +0x0, 0x0092c6a8) "\n\t"
        // 0x0066865C: push -1
        ".byte 0x6a,0xff\n\t"
        // 0x0066865E: push 0x87a49e
        ".byte 0x68\n\t"
        ".long " NFS_ASM_CODE(8889502) "\n\t"
        // 0x00668663: push eax
        ".byte 0x50\n\t"
        // 0x00668664: mov eax, 1
        ".byte 0xb8,0x01,0x00,0x00,0x00\n\t"
        // 0x00668669: test al, cl
        ".byte 0x84,0xc8\n\t"
        // 0x0066866B: mov dword ptr fs:[0], esp
        ".byte 0x64,0x89,0x25,0x00,0x00,0x00,0x00\n\t"
        // 0x00668672: jne 0x6686aa
        "jne L_typename_00668650_006686aa_%=\n\t"
        // 0x00668674: or dword ptr [0x92c6a8], eax
        ".byte 0x09,0x05\n\t"
        ".long " NFS_ASM_AT(bss_0092C6A8, +0x0, 0x0092c6a8) "\n\t"
        // 0x0066867A: push 0x8a9424
        ".byte 0x68\n\t"
        ".long " NFS_ASM_AT(rdata_008A9424, +0x0, 0x008a9424) "\n\t"
        // 0x0066867F: mov dword ptr [esp + 0xc], 0
        ".byte 0xc7,0x44,0x24,0x0c,0x00,0x00,0x00,0x00\n\t"
        // 0x00668687: call 0x5cc240
        "call " NFS_ASM_CODE(6079040) "\n\t"
        // 0x0066868C: mov ecx, dword ptr [esp + 0x14]
        ".byte 0x8b,0x4c,0x24,0x14\n\t"
        // 0x00668690: mov dword ptr [0x92c6a4], eax
        ".byte 0xa3\n\t"
        ".long " NFS_ASM_AT(bss_0092C6A4, +0x0, 0x0092c6a4) "\n\t"
        // 0x00668695: mov dword ptr [ecx], eax
        ".byte 0x89,0x01\n\t"
        // 0x00668697: add esp, 4
        ".byte 0x83,0xc4,0x04\n\t"
        // 0x0066869A: mov eax, ecx
        ".byte 0x8b,0xc1\n\t"
        // 0x0066869C: mov ecx, dword ptr [esp]
        ".byte 0x8b,0x0c,0x24\n\t"
        // 0x0066869F: mov dword ptr fs:[0], ecx
        ".byte 0x64,0x89,0x0d,0x00,0x00,0x00,0x00\n\t"
        // 0x006686A6: add esp, 0xc
        ".byte 0x83,0xc4,0x0c\n\t"
        // 0x006686A9: ret
        ".byte 0xc3\n\t"
        "L_typename_00668650_006686aa_%=:\n\t"
        // 0x006686AA: mov ecx, dword ptr [0x92c6a4]
        ".byte 0x8b,0x0d\n\t"
        ".long " NFS_ASM_AT(bss_0092C6A4, +0x0, 0x0092c6a4) "\n\t"
        // 0x006686B0: mov eax, dword ptr [esp + 0x10]
        ".byte 0x8b,0x44,0x24,0x10\n\t"
        // 0x006686B4: mov dword ptr [eax], ecx
        ".byte 0x89,0x08\n\t"
        // 0x006686B6: mov ecx, dword ptr [esp]
        ".byte 0x8b,0x0c,0x24\n\t"
        // 0x006686B9: mov dword ptr fs:[0], ecx
        ".byte 0x64,0x89,0x0d,0x00,0x00,0x00,0x00\n\t"
        // 0x006686C0: add esp, 0xc
        ".byte 0x83,0xc4,0x0c\n\t"
        // 0x006686C3: ret
        ".byte 0xc3\n\t"
        NFS_ASM_ENTRY(8889488)  // Guard cleanup; original action reads no incoming GP register.
        // 0x0087A490: mov eax, dword ptr [0x92c6a8]
        ".byte 0xa1\n\t"
        ".long " NFS_ASM_AT(bss_0092C6A8, +0x0, 0x0092c6a8) "\n\t"
        // 0x0087A495: and eax, 0xfffffffe
        ".byte 0x83,0xe0,0xfe\n\t"
        // 0x0087A498: mov dword ptr [0x92c6a8], eax
        ".byte 0xa3\n\t"
        ".long " NFS_ASM_AT(bss_0092C6A8, +0x0, 0x0092c6a8) "\n\t"
        // 0x0087A49D: ret
        ".byte 0xc3\n\t"
        NFS_ASM_ENTRY(8889502)  // EAX FuncInfo for original native EH handler.
        // 0x0087A49E: mov eax, 0x8dd930
        ".byte 0xb8\n\t"
        ".long " NFS_ASM_AT(rdata_008DD930, +0x0, 0x008dd930) "\n\t"
        // 0x0087A4A3: jmp 0x7c4cd0
        "jmp " NFS_ENTER_CXX_EXCEPTION_FRAME_SYMBOL "\n\t"
        ".att_syntax prefix"
        :
        :
        : "eax", "ecx", "edx", "cc", "memory");
    __builtin_unreachable();
}
// 0x006686D0  "RBSimpleParams"
__attribute__((naked)) unsigned* RBSimpleParams_TypeName([[maybe_unused]] unsigned* out) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        // 0x006686D0: mov eax, dword ptr fs:[0]
        ".byte 0x64,0xa1,0x00,0x00,0x00,0x00\n\t"
        // 0x006686D6: mov cl, byte ptr [0x92c6b0]
        ".byte 0x8a,0x0d\n\t"
        ".long " NFS_ASM_AT(bss_0092C6B0, +0x0, 0x0092c6b0) "\n\t"
        // 0x006686DC: push -1
        ".byte 0x6a,0xff\n\t"
        // 0x006686DE: push 0x87a4be
        ".byte 0x68\n\t"
        ".long " NFS_ASM_CODE(8889534) "\n\t"
        // 0x006686E3: push eax
        ".byte 0x50\n\t"
        // 0x006686E4: mov eax, 1
        ".byte 0xb8,0x01,0x00,0x00,0x00\n\t"
        // 0x006686E9: test al, cl
        ".byte 0x84,0xc8\n\t"
        // 0x006686EB: mov dword ptr fs:[0], esp
        ".byte 0x64,0x89,0x25,0x00,0x00,0x00,0x00\n\t"
        // 0x006686F2: jne 0x66872a
        "jne L_factory_006686d0_0066872a_%=\n\t"
        // 0x006686F4: or dword ptr [0x92c6b0], eax
        ".byte 0x09,0x05\n\t"
        ".long " NFS_ASM_AT(bss_0092C6B0, +0x0, 0x0092c6b0) "\n\t"
        // 0x006686FA: push 0x8a9434
        ".byte 0x68\n\t"
        ".long " NFS_ASM_AT(rdata_008A9434, +0x0, 0x008a9434) "\n\t"
        // 0x006686FF: mov dword ptr [esp + 0xc], 0
        ".byte 0xc7,0x44,0x24,0x0c,0x00,0x00,0x00,0x00\n\t"
        // 0x00668707: call 0x5cc240
        "call " NFS_ASM_CODE(6079040) "\n\t"
        // 0x0066870C: mov ecx, dword ptr [esp + 0x14]
        ".byte 0x8b,0x4c,0x24,0x14\n\t"
        // 0x00668710: mov dword ptr [0x92c6ac], eax
        ".byte 0xa3\n\t"
        ".long " NFS_ASM_AT(bss_0092C6AC, +0x0, 0x0092c6ac) "\n\t"
        // 0x00668715: mov dword ptr [ecx], eax
        ".byte 0x89,0x01\n\t"
        // 0x00668717: add esp, 4
        ".byte 0x83,0xc4,0x04\n\t"
        // 0x0066871A: mov eax, ecx
        ".byte 0x8b,0xc1\n\t"
        // 0x0066871C: mov ecx, dword ptr [esp]
        ".byte 0x8b,0x0c,0x24\n\t"
        // 0x0066871F: mov dword ptr fs:[0], ecx
        ".byte 0x64,0x89,0x0d,0x00,0x00,0x00,0x00\n\t"
        // 0x00668726: add esp, 0xc
        ".byte 0x83,0xc4,0x0c\n\t"
        // 0x00668729: ret
        ".byte 0xc3\n\t"
        "L_factory_006686d0_0066872a_%=:\n\t"
        // 0x0066872A: mov ecx, dword ptr [0x92c6ac]
        ".byte 0x8b,0x0d\n\t"
        ".long " NFS_ASM_AT(bss_0092C6AC, +0x0, 0x0092c6ac) "\n\t"
        // 0x00668730: mov eax, dword ptr [esp + 0x10]
        ".byte 0x8b,0x44,0x24,0x10\n\t"
        // 0x00668734: mov dword ptr [eax], ecx
        ".byte 0x89,0x08\n\t"
        // 0x00668736: mov ecx, dword ptr [esp]
        ".byte 0x8b,0x0c,0x24\n\t"
        // 0x00668739: mov dword ptr fs:[0], ecx
        ".byte 0x64,0x89,0x0d,0x00,0x00,0x00,0x00\n\t"
        // 0x00668740: add esp, 0xc
        ".byte 0x83,0xc4,0x0c\n\t"
        // 0x00668743: ret
        ".byte 0xc3\n\t"
        NFS_ASM_ENTRY(8889520)  // Guard cleanup; original action reads no incoming GP register.
        // 0x0087A4B0: mov eax, dword ptr [0x92c6b0]
        ".byte 0xa1\n\t"
        ".long " NFS_ASM_AT(bss_0092C6B0, +0x0, 0x0092c6b0) "\n\t"
        // 0x0087A4B5: and eax, 0xfffffffe
        ".byte 0x83,0xe0,0xfe\n\t"
        // 0x0087A4B8: mov dword ptr [0x92c6b0], eax
        ".byte 0xa3\n\t"
        ".long " NFS_ASM_AT(bss_0092C6B0, +0x0, 0x0092c6b0) "\n\t"
        // 0x0087A4BD: ret
        ".byte 0xc3\n\t"
        NFS_ASM_ENTRY(8889534)  // EAX FuncInfo for original native EH handler.
        // 0x0087A4BE: mov eax, 0x8dd954
        ".byte 0xb8\n\t"
        ".long " NFS_ASM_AT(rdata_008DD954, +0x0, 0x008dd954) "\n\t"
        // 0x0087A4C3: jmp 0x7c4cd0
        "jmp " NFS_ENTER_CXX_EXCEPTION_FRAME_SYMBOL "\n\t"
        ".att_syntax prefix"
        :
        :
        : "eax", "ecx", "edx", "cc", "memory");
    __builtin_unreachable();
}
// 0x00668750  "SuspensionParams"
__attribute__((naked)) unsigned* SuspensionParams_TypeName([[maybe_unused]] unsigned* out) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        // 0x00668750: mov eax, dword ptr fs:[0]
        ".byte 0x64,0xa1,0x00,0x00,0x00,0x00\n\t"
        // 0x00668756: mov cl, byte ptr [0x92c6b8]
        ".byte 0x8a,0x0d\n\t"
        ".long " NFS_ASM_AT(bss_0092C6B8, +0x0, 0x0092c6b8) "\n\t"
        // 0x0066875C: push -1
        ".byte 0x6a,0xff\n\t"
        // 0x0066875E: push 0x87a4de
        ".byte 0x68\n\t"
        ".long " NFS_ASM_CODE(8889566) "\n\t"
        // 0x00668763: push eax
        ".byte 0x50\n\t"
        // 0x00668764: mov eax, 1
        ".byte 0xb8,0x01,0x00,0x00,0x00\n\t"
        // 0x00668769: test al, cl
        ".byte 0x84,0xc8\n\t"
        // 0x0066876B: mov dword ptr fs:[0], esp
        ".byte 0x64,0x89,0x25,0x00,0x00,0x00,0x00\n\t"
        // 0x00668772: jne 0x6687aa
        "jne L_typename_00668750_006687aa_%=\n\t"
        // 0x00668774: or dword ptr [0x92c6b8], eax
        ".byte 0x09,0x05\n\t"
        ".long " NFS_ASM_AT(bss_0092C6B8, +0x0, 0x0092c6b8) "\n\t"
        // 0x0066877A: push 0x8a9444
        ".byte 0x68\n\t"
        ".long " NFS_ASM_AT(rdata_008A9444, +0x0, 0x008a9444) "\n\t"
        // 0x0066877F: mov dword ptr [esp + 0xc], 0
        ".byte 0xc7,0x44,0x24,0x0c,0x00,0x00,0x00,0x00\n\t"
        // 0x00668787: call 0x5cc240
        "call " NFS_ASM_CODE(6079040) "\n\t"
        // 0x0066878C: mov ecx, dword ptr [esp + 0x14]
        ".byte 0x8b,0x4c,0x24,0x14\n\t"
        // 0x00668790: mov dword ptr [0x92c6b4], eax
        ".byte 0xa3\n\t"
        ".long " NFS_ASM_AT(bss_0092C6B4, +0x0, 0x0092c6b4) "\n\t"
        // 0x00668795: mov dword ptr [ecx], eax
        ".byte 0x89,0x01\n\t"
        // 0x00668797: add esp, 4
        ".byte 0x83,0xc4,0x04\n\t"
        // 0x0066879A: mov eax, ecx
        ".byte 0x8b,0xc1\n\t"
        // 0x0066879C: mov ecx, dword ptr [esp]
        ".byte 0x8b,0x0c,0x24\n\t"
        // 0x0066879F: mov dword ptr fs:[0], ecx
        ".byte 0x64,0x89,0x0d,0x00,0x00,0x00,0x00\n\t"
        // 0x006687A6: add esp, 0xc
        ".byte 0x83,0xc4,0x0c\n\t"
        // 0x006687A9: ret
        ".byte 0xc3\n\t"
        "L_typename_00668750_006687aa_%=:\n\t"
        // 0x006687AA: mov ecx, dword ptr [0x92c6b4]
        ".byte 0x8b,0x0d\n\t"
        ".long " NFS_ASM_AT(bss_0092C6B4, +0x0, 0x0092c6b4) "\n\t"
        // 0x006687B0: mov eax, dword ptr [esp + 0x10]
        ".byte 0x8b,0x44,0x24,0x10\n\t"
        // 0x006687B4: mov dword ptr [eax], ecx
        ".byte 0x89,0x08\n\t"
        // 0x006687B6: mov ecx, dword ptr [esp]
        ".byte 0x8b,0x0c,0x24\n\t"
        // 0x006687B9: mov dword ptr fs:[0], ecx
        ".byte 0x64,0x89,0x0d,0x00,0x00,0x00,0x00\n\t"
        // 0x006687C0: add esp, 0xc
        ".byte 0x83,0xc4,0x0c\n\t"
        // 0x006687C3: ret
        ".byte 0xc3\n\t"
        NFS_ASM_ENTRY(8889552)  // Guard cleanup; original action reads no incoming GP register.
        // 0x0087A4D0: mov eax, dword ptr [0x92c6b8]
        ".byte 0xa1\n\t"
        ".long " NFS_ASM_AT(bss_0092C6B8, +0x0, 0x0092c6b8) "\n\t"
        // 0x0087A4D5: and eax, 0xfffffffe
        ".byte 0x83,0xe0,0xfe\n\t"
        // 0x0087A4D8: mov dword ptr [0x92c6b8], eax
        ".byte 0xa3\n\t"
        ".long " NFS_ASM_AT(bss_0092C6B8, +0x0, 0x0092c6b8) "\n\t"
        // 0x0087A4DD: ret
        ".byte 0xc3\n\t"
        NFS_ASM_ENTRY(8889566)  // EAX FuncInfo for original native EH handler.
        // 0x0087A4DE: mov eax, 0x8dd978
        ".byte 0xb8\n\t"
        ".long " NFS_ASM_AT(rdata_008DD978, +0x0, 0x008dd978) "\n\t"
        // 0x0087A4E3: jmp 0x7c4cd0
        "jmp " NFS_ENTER_CXX_EXCEPTION_FRAME_SYMBOL "\n\t"
        ".att_syntax prefix"
        :
        :
        : "eax", "ecx", "edx", "cc", "memory");
    __builtin_unreachable();
}
// 0x006687D0  "EngineParams"
__attribute__((naked)) unsigned* EngineParams_TypeName([[maybe_unused]] unsigned* out) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        // 0x006687D0: mov eax, dword ptr fs:[0]
        ".byte 0x64,0xa1,0x00,0x00,0x00,0x00\n\t"
        // 0x006687D6: mov cl, byte ptr [0x92c6c0]
        ".byte 0x8a,0x0d\n\t"
        ".long " NFS_ASM_AT(bss_0092C6C0, +0x0, 0x0092c6c0) "\n\t"
        // 0x006687DC: push -1
        ".byte 0x6a,0xff\n\t"
        // 0x006687DE: push 0x87a4fe
        ".byte 0x68\n\t"
        ".long " NFS_ASM_CODE(8889598) "\n\t"
        // 0x006687E3: push eax
        ".byte 0x50\n\t"
        // 0x006687E4: mov eax, 1
        ".byte 0xb8,0x01,0x00,0x00,0x00\n\t"
        // 0x006687E9: test al, cl
        ".byte 0x84,0xc8\n\t"
        // 0x006687EB: mov dword ptr fs:[0], esp
        ".byte 0x64,0x89,0x25,0x00,0x00,0x00,0x00\n\t"
        // 0x006687F2: jne 0x66882a
        "jne L_typename_006687d0_0066882a_%=\n\t"
        // 0x006687F4: or dword ptr [0x92c6c0], eax
        ".byte 0x09,0x05\n\t"
        ".long " NFS_ASM_AT(bss_0092C6C0, +0x0, 0x0092c6c0) "\n\t"
        // 0x006687FA: push 0x8a9458
        ".byte 0x68\n\t"
        ".long " NFS_ASM_AT(rdata_008A9458, +0x0, 0x008a9458) "\n\t"
        // 0x006687FF: mov dword ptr [esp + 0xc], 0
        ".byte 0xc7,0x44,0x24,0x0c,0x00,0x00,0x00,0x00\n\t"
        // 0x00668807: call 0x5cc240
        "call " NFS_ASM_CODE(6079040) "\n\t"
        // 0x0066880C: mov ecx, dword ptr [esp + 0x14]
        ".byte 0x8b,0x4c,0x24,0x14\n\t"
        // 0x00668810: mov dword ptr [0x92c6bc], eax
        ".byte 0xa3\n\t"
        ".long " NFS_ASM_AT(bss_0092C6BC, +0x0, 0x0092c6bc) "\n\t"
        // 0x00668815: mov dword ptr [ecx], eax
        ".byte 0x89,0x01\n\t"
        // 0x00668817: add esp, 4
        ".byte 0x83,0xc4,0x04\n\t"
        // 0x0066881A: mov eax, ecx
        ".byte 0x8b,0xc1\n\t"
        // 0x0066881C: mov ecx, dword ptr [esp]
        ".byte 0x8b,0x0c,0x24\n\t"
        // 0x0066881F: mov dword ptr fs:[0], ecx
        ".byte 0x64,0x89,0x0d,0x00,0x00,0x00,0x00\n\t"
        // 0x00668826: add esp, 0xc
        ".byte 0x83,0xc4,0x0c\n\t"
        // 0x00668829: ret
        ".byte 0xc3\n\t"
        "L_typename_006687d0_0066882a_%=:\n\t"
        // 0x0066882A: mov ecx, dword ptr [0x92c6bc]
        ".byte 0x8b,0x0d\n\t"
        ".long " NFS_ASM_AT(bss_0092C6BC, +0x0, 0x0092c6bc) "\n\t"
        // 0x00668830: mov eax, dword ptr [esp + 0x10]
        ".byte 0x8b,0x44,0x24,0x10\n\t"
        // 0x00668834: mov dword ptr [eax], ecx
        ".byte 0x89,0x08\n\t"
        // 0x00668836: mov ecx, dword ptr [esp]
        ".byte 0x8b,0x0c,0x24\n\t"
        // 0x00668839: mov dword ptr fs:[0], ecx
        ".byte 0x64,0x89,0x0d,0x00,0x00,0x00,0x00\n\t"
        // 0x00668840: add esp, 0xc
        ".byte 0x83,0xc4,0x0c\n\t"
        // 0x00668843: ret
        ".byte 0xc3\n\t"
        NFS_ASM_ENTRY(8889584)  // Guard cleanup; original action reads no incoming GP register.
        // 0x0087A4F0: mov eax, dword ptr [0x92c6c0]
        ".byte 0xa1\n\t"
        ".long " NFS_ASM_AT(bss_0092C6C0, +0x0, 0x0092c6c0) "\n\t"
        // 0x0087A4F5: and eax, 0xfffffffe
        ".byte 0x83,0xe0,0xfe\n\t"
        // 0x0087A4F8: mov dword ptr [0x92c6c0], eax
        ".byte 0xa3\n\t"
        ".long " NFS_ASM_AT(bss_0092C6C0, +0x0, 0x0092c6c0) "\n\t"
        // 0x0087A4FD: ret
        ".byte 0xc3\n\t"
        NFS_ASM_ENTRY(8889598)  // EAX FuncInfo for original native EH handler.
        // 0x0087A4FE: mov eax, 0x8dd99c
        ".byte 0xb8\n\t"
        ".long " NFS_ASM_AT(rdata_008DD99C, +0x0, 0x008dd99c) "\n\t"
        // 0x0087A503: jmp 0x7c4cd0
        "jmp " NFS_ENTER_CXX_EXCEPTION_FRAME_SYMBOL "\n\t"
        ".att_syntax prefix"
        :
        :
        : "eax", "ecx", "edx", "cc", "memory");
    __builtin_unreachable();
}
// 0x00668850  "DamageParams"
__attribute__((naked)) unsigned* DamageParams_TypeName([[maybe_unused]] unsigned* out) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        // 0x00668850: mov eax, dword ptr fs:[0]
        ".byte 0x64,0xa1,0x00,0x00,0x00,0x00\n\t"
        // 0x00668856: mov cl, byte ptr [0x92c6c8]
        ".byte 0x8a,0x0d\n\t"
        ".long " NFS_ASM_AT(bss_0092C6C8, +0x0, 0x0092c6c8) "\n\t"
        // 0x0066885C: push -1
        ".byte 0x6a,0xff\n\t"
        // 0x0066885E: push 0x87a51e
        ".byte 0x68\n\t"
        ".long " NFS_ASM_CODE(8889630) "\n\t"
        // 0x00668863: push eax
        ".byte 0x50\n\t"
        // 0x00668864: mov eax, 1
        ".byte 0xb8,0x01,0x00,0x00,0x00\n\t"
        // 0x00668869: test al, cl
        ".byte 0x84,0xc8\n\t"
        // 0x0066886B: mov dword ptr fs:[0], esp
        ".byte 0x64,0x89,0x25,0x00,0x00,0x00,0x00\n\t"
        // 0x00668872: jne 0x6688aa
        "jne L_typename_00668850_006688aa_%=\n\t"
        // 0x00668874: or dword ptr [0x92c6c8], eax
        ".byte 0x09,0x05\n\t"
        ".long " NFS_ASM_AT(bss_0092C6C8, +0x0, 0x0092c6c8) "\n\t"
        // 0x0066887A: push 0x8a9468
        ".byte 0x68\n\t"
        ".long " NFS_ASM_AT(rdata_008A9468, +0x0, 0x008a9468) "\n\t"
        // 0x0066887F: mov dword ptr [esp + 0xc], 0
        ".byte 0xc7,0x44,0x24,0x0c,0x00,0x00,0x00,0x00\n\t"
        // 0x00668887: call 0x5cc240
        "call " NFS_ASM_CODE(6079040) "\n\t"
        // 0x0066888C: mov ecx, dword ptr [esp + 0x14]
        ".byte 0x8b,0x4c,0x24,0x14\n\t"
        // 0x00668890: mov dword ptr [0x92c6c4], eax
        ".byte 0xa3\n\t"
        ".long " NFS_ASM_AT(bss_0092C6C4, +0x0, 0x0092c6c4) "\n\t"
        // 0x00668895: mov dword ptr [ecx], eax
        ".byte 0x89,0x01\n\t"
        // 0x00668897: add esp, 4
        ".byte 0x83,0xc4,0x04\n\t"
        // 0x0066889A: mov eax, ecx
        ".byte 0x8b,0xc1\n\t"
        // 0x0066889C: mov ecx, dword ptr [esp]
        ".byte 0x8b,0x0c,0x24\n\t"
        // 0x0066889F: mov dword ptr fs:[0], ecx
        ".byte 0x64,0x89,0x0d,0x00,0x00,0x00,0x00\n\t"
        // 0x006688A6: add esp, 0xc
        ".byte 0x83,0xc4,0x0c\n\t"
        // 0x006688A9: ret
        ".byte 0xc3\n\t"
        "L_typename_00668850_006688aa_%=:\n\t"
        // 0x006688AA: mov ecx, dword ptr [0x92c6c4]
        ".byte 0x8b,0x0d\n\t"
        ".long " NFS_ASM_AT(bss_0092C6C4, +0x0, 0x0092c6c4) "\n\t"
        // 0x006688B0: mov eax, dword ptr [esp + 0x10]
        ".byte 0x8b,0x44,0x24,0x10\n\t"
        // 0x006688B4: mov dword ptr [eax], ecx
        ".byte 0x89,0x08\n\t"
        // 0x006688B6: mov ecx, dword ptr [esp]
        ".byte 0x8b,0x0c,0x24\n\t"
        // 0x006688B9: mov dword ptr fs:[0], ecx
        ".byte 0x64,0x89,0x0d,0x00,0x00,0x00,0x00\n\t"
        // 0x006688C0: add esp, 0xc
        ".byte 0x83,0xc4,0x0c\n\t"
        // 0x006688C3: ret
        ".byte 0xc3\n\t"
        NFS_ASM_ENTRY(8889616)  // Guard cleanup; original action reads no incoming GP register.
        // 0x0087A510: mov eax, dword ptr [0x92c6c8]
        ".byte 0xa1\n\t"
        ".long " NFS_ASM_AT(bss_0092C6C8, +0x0, 0x0092c6c8) "\n\t"
        // 0x0087A515: and eax, 0xfffffffe
        ".byte 0x83,0xe0,0xfe\n\t"
        // 0x0087A518: mov dword ptr [0x92c6c8], eax
        ".byte 0xa3\n\t"
        ".long " NFS_ASM_AT(bss_0092C6C8, +0x0, 0x0092c6c8) "\n\t"
        // 0x0087A51D: ret
        ".byte 0xc3\n\t"
        NFS_ASM_ENTRY(8889630)  // EAX FuncInfo for original native EH handler.
        // 0x0087A51E: mov eax, 0x8dd9c0
        ".byte 0xb8\n\t"
        ".long " NFS_ASM_AT(rdata_008DD9C0, +0x0, 0x008dd9c0) "\n\t"
        // 0x0087A523: jmp 0x7c4cd0
        "jmp " NFS_ENTER_CXX_EXCEPTION_FRAME_SYMBOL "\n\t"
        ".att_syntax prefix"
        :
        :
        : "eax", "ecx", "edx", "cc", "memory");
    __builtin_unreachable();
}

// 0x004040F0  "VehicleParams"
__attribute__((naked)) unsigned* VehicleParams_TypeName([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_GUARD(NFS_ASM_AT(data_0090D8FC, +0x0, 0x0090d8fc), NFS_ASM_AT(data_0090D8F8, +0x0, 0x0090d8f8), NFS_ASM_AT(rdata_00890BE0, +0x0, 0x00890be0), 8812000, 8812014, NFS_ASM_AT(rdata_008C8930, +0x0, 0x008c8930));
}
// 0x00404C70  "MSetTrafficSpeed"
__attribute__((naked)) unsigned* MSetTrafficSpeed__GetKind([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_GUARD(NFS_ASM_AT(data_0090D904, +0x0, 0x0090d904), NFS_ASM_AT(data_0090D900, +0x0, 0x0090d900), NFS_ASM_AT(setTrafficSpeedMessageKey, +0x0, 0x00890bfc), 8812064, 8812078, NFS_ASM_AT(rdata_008C8978, +0x0, 0x008c8978));
}
// 0x00405600  "MUnspawnCop"
__attribute__((naked)) unsigned* MUnspawnCop__GetKind([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_GUARD(NFS_ASM_AT(data_0090D90C, +0x0, 0x0090d90c), NFS_ASM_AT(data_0090D908, +0x0, 0x0090d908), NFS_ASM_AT(rdata_00890C24, +0x0, 0x00890c24), 8812096, 8812110, NFS_ASM_AT(rdata_008C899C, +0x0, 0x008c899c));
}
// 0x004056D0  "MSetCopAutoSpawnMode"
__attribute__((naked)) unsigned* MSetCopAutoSpawnMode__GetKind([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_GUARD(NFS_ASM_AT(data_0090D914, +0x0, 0x0090d914), NFS_ASM_AT(data_0090D910, +0x0, 0x0090d910), NFS_ASM_AT(rdata_00890C30, +0x0, 0x00890c30), 8812128, 8812142, NFS_ASM_AT(rdata_008C89C0, +0x0, 0x008c89c0));
}
// 0x00405750  "MSetCopsEnabled"
__attribute__((naked)) unsigned* MSetCopsEnabled__GetKind([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_GUARD(NFS_ASM_AT(data_0090D91C, +0x0, 0x0090d91c), NFS_ASM_AT(data_0090D918, +0x0, 0x0090d918), NFS_ASM_AT(rdata_00890C48, +0x0, 0x00890c48), 8812160, 8812174, NFS_ASM_AT(rdata_008C89E4, +0x0, 0x008c89e4));
}
// 0x004057F0  "MForcePursuitStart"
__attribute__((naked)) unsigned* MForcePursuitStart__GetKind([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_GUARD(NFS_ASM_AT(data_0090D924, +0x0, 0x0090d924), NFS_ASM_AT(data_0090D920, +0x0, 0x0090d920), NFS_ASM_AT(rdata_00890C58, +0x0, 0x00890c58), 8812192, 8812206, NFS_ASM_AT(rdata_008C8A08, +0x0, 0x008c8a08));
}
// 0x004058E0  "MNotifyPlayerRep"
__attribute__((naked)) unsigned* MNotifyPlayerRep__GetKind([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_GUARD(NFS_ASM_AT(data_0090D92C, +0x0, 0x0090d92c), NFS_ASM_AT(data_0090D928, +0x0, 0x0090d928), NFS_ASM_AT(rdata_00890C6C, +0x0, 0x00890c6c), 8812224, 8812238, NFS_ASM_AT(rdata_008C8A2C, +0x0, 0x008c8a2c));
}
// 0x004059C0  "MReqRoadBlock"
__attribute__((naked)) unsigned* MReqRoadBlock__GetKind([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_GUARD(NFS_ASM_AT(data_0090D934, +0x0, 0x0090d934), NFS_ASM_AT(data_0090D930, +0x0, 0x0090d930), NFS_ASM_AT(rdata_00890C80, +0x0, 0x00890c80), 8812256, 8812270, NFS_ASM_AT(rdata_008C8A50, +0x0, 0x008c8a50));
}
// 0x00405AA0  "MReqBackup"
__attribute__((naked)) unsigned* MReqBackup__GetKind([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_GUARD(NFS_ASM_AT(data_0090D93C, +0x0, 0x0090d93c), NFS_ASM_AT(data_0090D938, +0x0, 0x0090d938), NFS_ASM_AT(rdata_00890C90, +0x0, 0x00890c90), 8812288, 8812302, NFS_ASM_AT(rdata_008C8A74, +0x0, 0x008c8a74));
}
// 0x00405B70  "MBreakerStopCops"
__attribute__((naked)) unsigned* MBreakerStopCops__GetKind([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_GUARD(NFS_ASM_AT(data_0090D944, +0x0, 0x0090d944), NFS_ASM_AT(data_0090D940, +0x0, 0x0090d940), NFS_ASM_AT(rdata_00890C9C, +0x0, 0x00890c9c), 8812320, 8812334, NFS_ASM_AT(rdata_008C8A98, +0x0, 0x008c8a98));
}
// 0x00405C40  "MPerpEscaped"
__attribute__((naked)) unsigned* MPerpEscaped__GetKind([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_GUARD(NFS_ASM_AT(data_0090D94C, +0x0, 0x0090d94c), NFS_ASM_AT(data_0090D948, +0x0, 0x0090d948), NFS_ASM_AT(rdata_00890CB0, +0x0, 0x00890cb0), 8812352, 8812366, NFS_ASM_AT(rdata_008C8ABC, +0x0, 0x008c8abc));
}
// 0x00405D20  "MControlPathfinder"
__attribute__((naked)) unsigned* MControlPathfinder__GetKind([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_GUARD(NFS_ASM_AT(data_0090D954, +0x0, 0x0090d954), NFS_ASM_AT(data_0090D950, +0x0, 0x0090d950), NFS_ASM_AT(rdata_00890CC0, +0x0, 0x00890cc0), 8812384, 8812398, NFS_ASM_AT(rdata_008C8AE0, +0x0, 0x008c8ae0));
}
// 0x00407140  "MJackKnife"
__attribute__((naked)) unsigned* MJackKnife__GetKind([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_GUARD(NFS_ASM_AT(data_0090D95C, +0x0, 0x0090d95c), NFS_ASM_AT(data_0090D958, +0x0, 0x0090d958), NFS_ASM_AT(jackKnifeEventName, +0x0, 0x00890d48), 8812544, 8812558, NFS_ASM_AT(rdata_008C8B94, +0x0, 0x008c8b94));
}
// 0x004080D0  "MPerpBusted"
__attribute__((naked)) unsigned* MPerpBusted__GetKind([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_GUARD(NFS_ASM_AT(data_0090D964, +0x0, 0x0090d964), NFS_ASM_AT(data_0090D960, +0x0, 0x0090d960), NFS_ASM_AT(rdata_00890D98, +0x0, 0x00890d98), 8812896, 8812910, NFS_ASM_AT(rdata_008C8D20, +0x0, 0x008c8d20));
}
// 0x0040A740  "MNotifyPursuitLength"
__attribute__((naked)) unsigned* MNotifyPursuitLength__GetKind([[maybe_unused]] unsigned* out) {
    NFS_NATIVE_HASH_GUARD(NFS_ASM_AT(data_0090D96C, +0x0, 0x0090d96c), NFS_ASM_AT(data_0090D968, +0x0, 0x0090d968), NFS_ASM_AT(rdata_00890E0C, +0x4, 0x00890e10), 8813120, 8813134, NFS_ASM_AT(rdata_008C8DF4, +0x0, 0x008c8df4));
}


#undef NFS_NATIVE_HASH_GUARD

}  // namespace nfs::message

NFS_BIND_CODE(0x00469b10, nfs::message::MGamePlayMoment__GetKind);
NFS_DIAGNOSTIC_CODE(0x00469b10, nfs::message::MGamePlayMoment__GetKind);
NFS_BIND_CODE(0x00469c50, nfs::message::MICECameraFinished__GetKind);
NFS_DIAGNOSTIC_CODE(0x00469c50, nfs::message::MICECameraFinished__GetKind);
NFS_BIND_CODE(0x00469d20, nfs::message::MMiscSound__GetKind);
NFS_DIAGNOSTIC_CODE(0x00469d20, nfs::message::MMiscSound__GetKind);
NFS_BIND_CODE(0x0046a5b0, nfs::message::MJumpCut__GetKind);
NFS_DIAGNOSTIC_CODE(0x0046a5b0, nfs::message::MJumpCut__GetKind);
NFS_BIND_CODE(0x004ae2c0, nfs::message::MNotifyMusicFlow__GetKind);
NFS_DIAGNOSTIC_CODE(0x004ae2c0, nfs::message::MNotifyMusicFlow__GetKind);
NFS_BIND_CODE(0x004b0e60, nfs::message::MAIEngineRev__GetKind);
NFS_DIAGNOSTIC_CODE(0x004b0e60, nfs::message::MAIEngineRev__GetKind);
NFS_BIND_CODE(0x004b39c0, nfs::message::MNotifyVehicleDestroyed__GetKind);
NFS_DIAGNOSTIC_CODE(0x004b39c0, nfs::message::MNotifyVehicleDestroyed__GetKind);
NFS_BIND_CODE(0x004b3a50, nfs::message::MCountdownDone__GetKind);
NFS_DIAGNOSTIC_CODE(0x004b3a50, nfs::message::MCountdownDone__GetKind);
NFS_BIND_CODE(0x004b5880, nfs::message::MPursuitBreaker__GetKind);
NFS_DIAGNOSTIC_CODE(0x004b5880, nfs::message::MPursuitBreaker__GetKind);
NFS_BIND_CODE(0x004d27b0, nfs::message::MAudioReflection__GetKind);
NFS_DIAGNOSTIC_CODE(0x004d27b0, nfs::message::MAudioReflection__GetKind);
NFS_BIND_CODE(0x005107c0, nfs::message::MNotifyRaceAbandoned__GetKind);
NFS_DIAGNOSTIC_CODE(0x005107c0, nfs::message::MNotifyRaceAbandoned__GetKind);
NFS_BIND_CODE(0x00511740, nfs::message::MFlowReadyForOutro__GetKind);
NFS_DIAGNOSTIC_CODE(0x00511740, nfs::message::MFlowReadyForOutro__GetKind);
NFS_BIND_CODE(0x00568f40, nfs::message::MEnterSafeHouse__GetKind);
NFS_DIAGNOSTIC_CODE(0x00568f40, nfs::message::MEnterSafeHouse__GetKind);
NFS_BIND_CODE(0x0056a9b0, nfs::message::MNotifyMessageDone__GetKind);
NFS_DIAGNOSTIC_CODE(0x0056a9b0, nfs::message::MNotifyMessageDone__GetKind);
NFS_BIND_CODE(0x0056b270, nfs::message::MAcceptEnterCareerEvent__GetKind);
NFS_DIAGNOSTIC_CODE(0x0056b270, nfs::message::MAcceptEnterCareerEvent__GetKind);
NFS_BIND_CODE(0x0056b340, nfs::message::MDeclineEnterCareerEvent__GetKind);
NFS_DIAGNOSTIC_CODE(0x0056b340, nfs::message::MDeclineEnterCareerEvent__GetKind);
NFS_BIND_CODE(0x0056b4f0, nfs::message::MNotifyMovieFinished__GetKind);
NFS_DIAGNOSTIC_CODE(0x0056b4f0, nfs::message::MNotifyMovieFinished__GetKind);
NFS_BIND_CODE(0x005db010, nfs::message::MTriggerEnter__GetKind);
NFS_DIAGNOSTIC_CODE(0x005db010, nfs::message::MTriggerEnter__GetKind);
NFS_BIND_CODE(0x005db0f0, nfs::message::MTriggerExit__GetKind);
NFS_DIAGNOSTIC_CODE(0x005db0f0, nfs::message::MTriggerExit__GetKind);
NFS_BIND_CODE(0x005db1d0, nfs::message::MTriggerInside__GetKind);
NFS_DIAGNOSTIC_CODE(0x005db1d0, nfs::message::MTriggerInside__GetKind);
NFS_BIND_CODE(0x005db6f0, nfs::message::MStateEnter__GetKind);
NFS_DIAGNOSTIC_CODE(0x005db6f0, nfs::message::MStateEnter__GetKind);
NFS_BIND_CODE(0x005db770, nfs::message::MStateExit__GetKind);
NFS_DIAGNOSTIC_CODE(0x005db770, nfs::message::MStateExit__GetKind);
NFS_BIND_CODE(0x005db8a0, nfs::message::MNotifyRaceTime__GetKind);
NFS_DIAGNOSTIC_CODE(0x005db8a0, nfs::message::MNotifyRaceTime__GetKind);
NFS_BIND_CODE(0x005db990, nfs::message::MNotifyRaceTimeSecTick__GetKind);
NFS_DIAGNOSTIC_CODE(0x005db990, nfs::message::MNotifyRaceTimeSecTick__GetKind);
NFS_BIND_CODE(0x005dba70, nfs::message::MNotifyRaceTimeExpired__GetKind);
NFS_DIAGNOSTIC_CODE(0x005dba70, nfs::message::MNotifyRaceTimeExpired__GetKind);
NFS_BIND_CODE(0x005dbb40, nfs::message::MLoadingComplete__GetKind);
NFS_DIAGNOSTIC_CODE(0x005dbb40, nfs::message::MLoadingComplete__GetKind);
NFS_BIND_CODE(0x005dd5f0, nfs::message::MNotifyMilestoneProgress__GetKind);
NFS_DIAGNOSTIC_CODE(0x005dd5f0, nfs::message::MNotifyMilestoneProgress__GetKind);
NFS_BIND_CODE(0x005dd6d0, nfs::message::MEnteringGameplay__GetKind);
NFS_DIAGNOSTIC_CODE(0x005dd6d0, nfs::message::MEnteringGameplay__GetKind);
NFS_BIND_CODE(0x005dddc0, nfs::message::MNotifyTimer__GetKind);
NFS_DIAGNOSTIC_CODE(0x005dddc0, nfs::message::MNotifyTimer__GetKind);
NFS_BIND_CODE(0x005de370, nfs::message::MNotifyMilestoneReached__GetKind);
NFS_DIAGNOSTIC_CODE(0x005de370, nfs::message::MNotifyMilestoneReached__GetKind);
NFS_BIND_CODE(0x00604270, nfs::message::MNISComplete__GetKind);
NFS_DIAGNOSTIC_CODE(0x00604270, nfs::message::MNISComplete__GetKind);
NFS_BIND_CODE(0x00604350, nfs::message::MNotifySpeedTrap__GetKind);
NFS_DIAGNOSTIC_CODE(0x00604350, nfs::message::MNotifySpeedTrap__GetKind);
NFS_BIND_CODE(0x00604440, nfs::message::MNotifyRacePlacement__GetKind);
NFS_DIAGNOSTIC_CODE(0x00604440, nfs::message::MNotifyRacePlacement__GetKind);
NFS_BIND_CODE(0x00604530, nfs::message::MNotifyKnockedOut__GetKind);
NFS_DIAGNOSTIC_CODE(0x00604530, nfs::message::MNotifyKnockedOut__GetKind);
NFS_BIND_CODE(0x006046c0, nfs::message::MNotifyChallengePassed__GetKind);
NFS_DIAGNOSTIC_CODE(0x006046c0, nfs::message::MNotifyChallengePassed__GetKind);
NFS_BIND_CODE(0x006047a0, nfs::message::MNotifyFinished__GetKind);
NFS_DIAGNOSTIC_CODE(0x006047a0, nfs::message::MNotifyFinished__GetKind);
NFS_BIND_CODE(0x00620ff0, nfs::message::SmackableParams_TypeName);
NFS_DIAGNOSTIC_CODE(0x00620ff0, nfs::message::SmackableParams_TypeName);
NFS_BIND_CODE(0x00621a00, nfs::message::MNotifyEngineBlown__GetKind);
NFS_DIAGNOSTIC_CODE(0x00621a00, nfs::message::MNotifyEngineBlown__GetKind);
NFS_BIND_CODE(0x00621ad0, nfs::message::MEnterRaceOverFlow__GetKind);
NFS_DIAGNOSTIC_CODE(0x00621ad0, nfs::message::MEnterRaceOverFlow__GetKind);
NFS_BIND_CODE(0x006244c0, nfs::message::ExplosionParams_TypeName);
NFS_DIAGNOSTIC_CODE(0x006244c0, nfs::message::ExplosionParams_TypeName);
NFS_BIND_CODE(0x00624a40, nfs::message::MRestartRace__GetKind);
NFS_DIAGNOSTIC_CODE(0x00624a40, nfs::message::MRestartRace__GetKind);
NFS_BIND_CODE(0x006251e0, nfs::message::MEnterFreeRoam__GetKind);
NFS_DIAGNOSTIC_CODE(0x006251e0, nfs::message::MEnterFreeRoam__GetKind);
NFS_BIND_CODE(0x00625c90, nfs::message::MEnterPostRaceFlow__GetKind);
NFS_DIAGNOSTIC_CODE(0x00625c90, nfs::message::MEnterPostRaceFlow__GetKind);
NFS_BIND_CODE(0x00625e60, nfs::message::MNotifyCellCallComplete__GetKind);
NFS_DIAGNOSTIC_CODE(0x00625e60, nfs::message::MNotifyCellCallComplete__GetKind);
NFS_BIND_CODE(0x00625ef0, nfs::message::MNotifyCellCallStarted__GetKind);
NFS_DIAGNOSTIC_CODE(0x00625ef0, nfs::message::MNotifyCellCallStarted__GetKind);
NFS_BIND_CODE(0x006260e0, nfs::message::MNotifyOnlineRaceOver__GetKind);
NFS_DIAGNOSTIC_CODE(0x006260e0, nfs::message::MNotifyOnlineRaceOver__GetKind);
NFS_BIND_CODE(0x00626280, nfs::message::MNotifySimTick__GetKind);
NFS_DIAGNOSTIC_CODE(0x00626280, nfs::message::MNotifySimTick__GetKind);
NFS_BIND_CODE(0x00626350, nfs::message::MNotifySpeechStatus__GetKind);
NFS_DIAGNOSTIC_CODE(0x00626350, nfs::message::MNotifySpeechStatus__GetKind);
NFS_BIND_CODE(0x00626480, nfs::message::MPlayerEnterPursuit__GetKind);
NFS_DIAGNOSTIC_CODE(0x00626480, nfs::message::MPlayerEnterPursuit__GetKind);
NFS_BIND_CODE(0x00626550, nfs::message::MPursuitOver__GetKind);
NFS_DIAGNOSTIC_CODE(0x00626550, nfs::message::MPursuitOver__GetKind);
NFS_BIND_CODE(0x006265d0, nfs::message::MQuitToFrontEnd__GetKind);
NFS_DIAGNOSTIC_CODE(0x006265d0, nfs::message::MQuitToFrontEnd__GetKind);
NFS_BIND_CODE(0x00626720, nfs::message::MSpawnCop__GetKind);
NFS_DIAGNOSTIC_CODE(0x00626720, nfs::message::MSpawnCop__GetKind);
NFS_BIND_CODE(0x00626850, nfs::message::MSpawnTraffic__GetKind);
NFS_DIAGNOSTIC_CODE(0x00626850, nfs::message::MSpawnTraffic__GetKind);
NFS_BIND_CODE(0x006685d0, nfs::message::Id_AIParams);
NFS_DIAGNOSTIC_CODE(0x006685d0, nfs::message::Id_AIParams);
NFS_BIND_CODE(0x00668650, nfs::message::RBComplexParams_TypeName);
NFS_DIAGNOSTIC_CODE(0x00668650, nfs::message::RBComplexParams_TypeName);
NFS_BIND_CODE(0x006686d0, nfs::message::RBSimpleParams_TypeName);
NFS_DIAGNOSTIC_CODE(0x006686d0, nfs::message::RBSimpleParams_TypeName);
NFS_BIND_CODE(0x00668750, nfs::message::SuspensionParams_TypeName);
NFS_DIAGNOSTIC_CODE(0x00668750, nfs::message::SuspensionParams_TypeName);
NFS_BIND_CODE(0x006687d0, nfs::message::EngineParams_TypeName);
NFS_DIAGNOSTIC_CODE(0x006687d0, nfs::message::EngineParams_TypeName);
NFS_BIND_CODE(0x00668850, nfs::message::DamageParams_TypeName);
NFS_DIAGNOSTIC_CODE(0x00668850, nfs::message::DamageParams_TypeName);

// Batch 19. Fifteen more of the same family, all in the cop and traffic
// code at the bottom of the image.
NFS_BIND_CODE(0x004040f0, nfs::message::VehicleParams_TypeName);
NFS_DIAGNOSTIC_CODE(0x004040f0, nfs::message::VehicleParams_TypeName);
NFS_BIND_CODE(0x00404c70, nfs::message::MSetTrafficSpeed__GetKind);
NFS_DIAGNOSTIC_CODE(0x00404c70, nfs::message::MSetTrafficSpeed__GetKind);
NFS_BIND_CODE(0x00405600, nfs::message::MUnspawnCop__GetKind);
NFS_DIAGNOSTIC_CODE(0x00405600, nfs::message::MUnspawnCop__GetKind);
NFS_BIND_CODE(0x004056d0, nfs::message::MSetCopAutoSpawnMode__GetKind);
NFS_DIAGNOSTIC_CODE(0x004056d0, nfs::message::MSetCopAutoSpawnMode__GetKind);
NFS_BIND_CODE(0x00405750, nfs::message::MSetCopsEnabled__GetKind);
NFS_DIAGNOSTIC_CODE(0x00405750, nfs::message::MSetCopsEnabled__GetKind);
NFS_BIND_CODE(0x004057f0, nfs::message::MForcePursuitStart__GetKind);
NFS_DIAGNOSTIC_CODE(0x004057f0, nfs::message::MForcePursuitStart__GetKind);
NFS_BIND_CODE(0x004058e0, nfs::message::MNotifyPlayerRep__GetKind);
NFS_DIAGNOSTIC_CODE(0x004058e0, nfs::message::MNotifyPlayerRep__GetKind);
NFS_BIND_CODE(0x004059c0, nfs::message::MReqRoadBlock__GetKind);
NFS_DIAGNOSTIC_CODE(0x004059c0, nfs::message::MReqRoadBlock__GetKind);
NFS_BIND_CODE(0x00405aa0, nfs::message::MReqBackup__GetKind);
NFS_DIAGNOSTIC_CODE(0x00405aa0, nfs::message::MReqBackup__GetKind);
NFS_BIND_CODE(0x00405b70, nfs::message::MBreakerStopCops__GetKind);
NFS_DIAGNOSTIC_CODE(0x00405b70, nfs::message::MBreakerStopCops__GetKind);
NFS_BIND_CODE(0x00405c40, nfs::message::MPerpEscaped__GetKind);
NFS_DIAGNOSTIC_CODE(0x00405c40, nfs::message::MPerpEscaped__GetKind);
NFS_BIND_CODE(0x00405d20, nfs::message::MControlPathfinder__GetKind);
NFS_DIAGNOSTIC_CODE(0x00405d20, nfs::message::MControlPathfinder__GetKind);
NFS_BIND_CODE(0x00407140, nfs::message::MJackKnife__GetKind);
NFS_DIAGNOSTIC_CODE(0x00407140, nfs::message::MJackKnife__GetKind);
NFS_BIND_CODE(0x004080d0, nfs::message::MPerpBusted__GetKind);
NFS_DIAGNOSTIC_CODE(0x004080d0, nfs::message::MPerpBusted__GetKind);
NFS_BIND_CODE(0x0040a740, nfs::message::MNotifyPursuitLength__GetKind);
NFS_DIAGNOSTIC_CODE(0x0040a740, nfs::message::MNotifyPursuitLength__GetKind);
