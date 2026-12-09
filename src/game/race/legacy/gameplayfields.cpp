#include "core/hook.h"
#include "core/original.h"
#include "game/race/racers/gracerinfo.h"
#include "game/race/legacy/gracestatus.h"

// The small bodies of the race itself: status, custom rules, triggers and the
// racer record.
//
// Nine of them, out of msvc/. GRaceStatus carries four, GRaceCustom two, and
// the trigger, the character and the racer info one each; all nine were
// compiled by EA in zGameplay.obj. Two witnesses, established apart, both
// saying gameplay.

namespace nfs::race {


// 0x005DB3E0
void NFS_THISCALL GRaceStatus_SetIsLoading(void* self, unsigned char value) {
    auto* const race_status = static_cast<GRaceStatus*>(self); race_status->loadingFlag = value; }
// 0x005DBF30
void NFS_STDCALL GRaceStatus_AddSpeedTrapToMap(unsigned) {}
// 0x005DC6B0
void NFS_THISCALL GRacerInfo_SetName(void* self, unsigned value) {
    auto* const racer_info = static_cast<GRacerInfo*>(self); racer_info->displayName = value; }


// 0x005EF420
unsigned GTrigger_GetType() { return 0x5u; }
// 0x00604040
void NFS_THISCALL GRaceStatus_SetTaskTime(void* self, unsigned value) {
    auto* const race_status = static_cast<GRaceStatus*>(self); race_status->taskTime = value; }
// 0x00604050
void NFS_THISCALL GRaceStatus_SetActivelyRacing(void* self, unsigned char value) {
    auto* const race_status = static_cast<GRaceStatus*>(self); race_status->activelyRacing = value; }

}  // namespace nfs::race

NFS_BIND_CODE(0x005db3e0, nfs::race::GRaceStatus_SetIsLoading);
NFS_DIAGNOSTIC_CODE(0x005db3e0, nfs::race::GRaceStatus_SetIsLoading);
NFS_BIND_CODE(0x005dbf30, nfs::race::GRaceStatus_AddSpeedTrapToMap);
NFS_DIAGNOSTIC_CODE(0x005dbf30, nfs::race::GRaceStatus_AddSpeedTrapToMap);
NFS_BIND_CODE(0x005dc6b0, nfs::race::GRacerInfo_SetName);
NFS_DIAGNOSTIC_CODE(0x005dc6b0, nfs::race::GRacerInfo_SetName);
NFS_BIND_CODE(0x005ef420, nfs::race::GTrigger_GetType);
NFS_DIAGNOSTIC_CODE(0x005ef420, nfs::race::GTrigger_GetType);
NFS_BIND_CODE(0x00604040, nfs::race::GRaceStatus_SetTaskTime);
NFS_DIAGNOSTIC_CODE(0x00604040, nfs::race::GRaceStatus_SetTaskTime);
NFS_BIND_CODE(0x00604050, nfs::race::GRaceStatus_SetActivelyRacing);
NFS_DIAGNOSTIC_CODE(0x00604050, nfs::race::GRaceStatus_SetActivelyRacing);
