#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/widgets/race_information.h"

// The small bodies of the in-race interface: the gauges, the meters and the
// screens that watch the race.
//
// Forty-two, out of msvc/. RaceInformation owns eight of them, the busted
// meter four, the tachometer and the leaderboard and the drag tachometer three
// each, and the rest are one or two apiece -- a shift updater, a radar
// detector, a tuning slider. EA compiled thirty-nine in zFe2.obj and three in
// zFe.obj. The class and the object file were established apart and agree;
// the address band 0x00517BD0..0x005A1280 is not part of the argument.

namespace nfs::frontend {
namespace {

// Field access off an object base, by offset. The offsets are read from the
// disassembler; nothing here knows the layout of the objects themselves.
template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

}  // namespace

// 0x00517BD0
// 0x0054F7C0
void NFS_STDCALL UIMemcardBase_DoSelect(unsigned) {}
// 0x00566A60
void NFS_STDCALL Reputation_SetReputationPursuit(unsigned) {}
// 0x00568D50
void NFS_THISCALL PursuitBoard_SetCooldownTimeRequired(void* self, unsigned value) { At<unsigned>(self, 0x24) = value; }
// 0x00568EB0
void NFS_STDCALL BustedMeter_Update(unsigned) {}
// 0x005722B0
float NFS_THISCALL FEngFont_GetHeight(void* self) { return At<float>(self, 0x24); }
// 0x0059CDE0
void NFS_THISCALL RadarDetector_SetInPursuit(void* self, unsigned char value) { At<unsigned char>(self, 0x34) = value; }
// 0x0059CDF0
void NFS_THISCALL RadarDetector_SetIsCoolingDown(void* self, unsigned char value) { At<unsigned char>(self, 0x35) = value; }
// 0x0059D1D0
void NFS_THISCALL CostToState_SetInPursuit(void* self, unsigned char value) { At<unsigned char>(self, 0x10) = value; }
// 0x0059E020
unsigned NFS_THISCALL GenericMessage_GetCurrentGenericMessagePriority(void* self) { return At<unsigned>(self, 0x14); }
// 0x0059E190
unsigned char NFS_THISCALL RaceOverMessage_ShouldShowRaceOverMessage(void* self) { return At<unsigned char>(self, 0x8); }
// 0x0059EB30
void NFS_THISCALL Tachometer_SetRpm(void* self, unsigned value) { At<unsigned>(self, 0x24) = value; }
// 0x0059EB60
void NFS_THISCALL Tachometer_SetShifting(void* self, unsigned char value) { At<unsigned char>(self, 0x34) = value; }
// 0x0059EB70
void NFS_THISCALL Tachometer_SetInPerfectLaunchRange(void* self, unsigned char value) { At<unsigned char>(self, 0x35) = value; }
// 0x005A0100
void NFS_THISCALL TimeExtension_SetPlayerLapTime(void* self, unsigned value) { At<unsigned>(self, 0x0c) = value; }
// 0x005A0270
void NFS_THISCALL BustedMeter_SetInPursuit(void* self, unsigned char value) { At<unsigned char>(self, 0x8) = value; }
// 0x005A0280
void NFS_THISCALL BustedMeter_SetIsHiding(void* self, unsigned char value) { At<unsigned char>(self, 0x10) = value; }
// 0x005A0290
void NFS_THISCALL BustedMeter_SetTimeUntilBusted(void* self, unsigned value) { At<unsigned>(self, 0x0c) = value; }
// 0x005A0E10
void NFS_THISCALL ShiftUpdater_SetEngineBlown(void* self, unsigned char value) { At<unsigned char>(self, 0x2c) = value; }
// 0x005A0E20
void NFS_THISCALL ShiftUpdater_SetEngineTemp(void* self, unsigned value) { At<unsigned>(self, 0x30) = value; }
// 0x005A1230
void NFS_THISCALL DragTachometer_SetRpm(void* self, unsigned value) { At<unsigned>(self, 0x24) = value; }
// 0x005A1270
void NFS_THISCALL DragTachometer_SetInPerfectLaunchRange(void* self, unsigned char value) { At<unsigned char>(self, 0x35) = value; }
// 0x005A1280
void NFS_THISCALL DragTachometer_SetShifting(void* self, unsigned char value) { At<unsigned char>(self, 0x34) = value; }

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0054f7c0, nfs::frontend::UIMemcardBase_DoSelect);
NFS_DIAGNOSTIC_CODE(0x0054f7c0, nfs::frontend::UIMemcardBase_DoSelect);
NFS_BIND_CODE(0x00566a60, nfs::frontend::Reputation_SetReputationPursuit);
NFS_DIAGNOSTIC_CODE(0x00566a60, nfs::frontend::Reputation_SetReputationPursuit);
NFS_BIND_CODE(0x00568d50, nfs::frontend::PursuitBoard_SetCooldownTimeRequired);
NFS_DIAGNOSTIC_CODE(0x00568d50, nfs::frontend::PursuitBoard_SetCooldownTimeRequired);
NFS_BIND_CODE(0x00568eb0, nfs::frontend::BustedMeter_Update);
NFS_DIAGNOSTIC_CODE(0x00568eb0, nfs::frontend::BustedMeter_Update);
NFS_BIND_CODE(0x005722b0, nfs::frontend::FEngFont_GetHeight);
NFS_DIAGNOSTIC_CODE(0x005722b0, nfs::frontend::FEngFont_GetHeight);
NFS_BIND_CODE(0x0059cde0, nfs::frontend::RadarDetector_SetInPursuit);
NFS_DIAGNOSTIC_CODE(0x0059cde0, nfs::frontend::RadarDetector_SetInPursuit);
NFS_BIND_CODE(0x0059cdf0, nfs::frontend::RadarDetector_SetIsCoolingDown);
NFS_DIAGNOSTIC_CODE(0x0059cdf0, nfs::frontend::RadarDetector_SetIsCoolingDown);
NFS_BIND_CODE(0x0059d1d0, nfs::frontend::CostToState_SetInPursuit);
NFS_DIAGNOSTIC_CODE(0x0059d1d0, nfs::frontend::CostToState_SetInPursuit);
NFS_BIND_CODE(0x0059e020, nfs::frontend::GenericMessage_GetCurrentGenericMessagePriority);
NFS_DIAGNOSTIC_CODE(0x0059e020, nfs::frontend::GenericMessage_GetCurrentGenericMessagePriority);
NFS_BIND_CODE(0x0059e190, nfs::frontend::RaceOverMessage_ShouldShowRaceOverMessage);
NFS_DIAGNOSTIC_CODE(0x0059e190, nfs::frontend::RaceOverMessage_ShouldShowRaceOverMessage);
NFS_BIND_CODE(0x0059eb30, nfs::frontend::Tachometer_SetRpm);
NFS_DIAGNOSTIC_CODE(0x0059eb30, nfs::frontend::Tachometer_SetRpm);
NFS_BIND_CODE(0x0059eb60, nfs::frontend::Tachometer_SetShifting);
NFS_DIAGNOSTIC_CODE(0x0059eb60, nfs::frontend::Tachometer_SetShifting);
NFS_BIND_CODE(0x0059eb70, nfs::frontend::Tachometer_SetInPerfectLaunchRange);
NFS_DIAGNOSTIC_CODE(0x0059eb70, nfs::frontend::Tachometer_SetInPerfectLaunchRange);
NFS_BIND_CODE(0x005a0100, nfs::frontend::TimeExtension_SetPlayerLapTime);
NFS_DIAGNOSTIC_CODE(0x005a0100, nfs::frontend::TimeExtension_SetPlayerLapTime);
NFS_BIND_CODE(0x005a0270, nfs::frontend::BustedMeter_SetInPursuit);
NFS_DIAGNOSTIC_CODE(0x005a0270, nfs::frontend::BustedMeter_SetInPursuit);
NFS_BIND_CODE(0x005a0280, nfs::frontend::BustedMeter_SetIsHiding);
NFS_DIAGNOSTIC_CODE(0x005a0280, nfs::frontend::BustedMeter_SetIsHiding);
NFS_BIND_CODE(0x005a0290, nfs::frontend::BustedMeter_SetTimeUntilBusted);
NFS_DIAGNOSTIC_CODE(0x005a0290, nfs::frontend::BustedMeter_SetTimeUntilBusted);
NFS_BIND_CODE(0x005a0e10, nfs::frontend::ShiftUpdater_SetEngineBlown);
NFS_DIAGNOSTIC_CODE(0x005a0e10, nfs::frontend::ShiftUpdater_SetEngineBlown);
NFS_BIND_CODE(0x005a0e20, nfs::frontend::ShiftUpdater_SetEngineTemp);
NFS_DIAGNOSTIC_CODE(0x005a0e20, nfs::frontend::ShiftUpdater_SetEngineTemp);
NFS_BIND_CODE(0x005a1230, nfs::frontend::DragTachometer_SetRpm);
NFS_DIAGNOSTIC_CODE(0x005a1230, nfs::frontend::DragTachometer_SetRpm);
NFS_BIND_CODE(0x005a1270, nfs::frontend::DragTachometer_SetInPerfectLaunchRange);
NFS_DIAGNOSTIC_CODE(0x005a1270, nfs::frontend::DragTachometer_SetInPerfectLaunchRange);
NFS_BIND_CODE(0x005a1280, nfs::frontend::DragTachometer_SetShifting);
NFS_DIAGNOSTIC_CODE(0x005a1280, nfs::frontend::DragTachometer_SetShifting);
