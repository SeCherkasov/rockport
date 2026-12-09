#include "game/race/racers/racer_info.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::race {
void NFS_THISCALL ForceStop_5e9240(void* self) {
    static_cast<RacerInfo*>(self)->ForceStop();
}
void NFS_THISCALL SaveStartPosition_600540(void* self) {
    static_cast<RacerInfo*>(self)->SaveStartPosition();
}
bool NFS_THISCALL ChooseBossName_600730(void* self) {
    return RacerInfo::ChooseBossName(static_cast<RacerInfo*>(self));
}
void NFS_THISCALL StartLap_602200(void* self, int lap) {
    static_cast<RacerInfo*>(self)->StartLap(lap);
}
void NFS_THISCALL StartRace_6032a0(void* self) {
    static_cast<RacerInfo*>(self)->StartRace();
}
void NFS_THISCALL GRacerInfo_StartCheckpoint(void* self, int phase) {
    static_cast<RacerInfo*>(self)->StartCheckpoint(phase);
}
void NFS_THISCALL StepRacerRecord_5e92e0(void* self, float step) {
    static_cast<RacerInfo*>(self)->UpdateProgress(step);
}
template <unsigned Flag>
void NFS_THISCALL StopTimers(void* self) {
    static_cast<RacerInfo*>(self)->StopTimers(Flag);
}
}  // namespace nfs::race

NFS_BIND_CODE(0x005e9240, nfs::race::ForceStop_5e9240);
NFS_DIAGNOSTIC_CODE(0x005e9240, nfs::race::ForceStop_5e9240);
NFS_BIND_CODE(0x00600540, nfs::race::SaveStartPosition_600540);
NFS_DIAGNOSTIC_CODE(0x00600540, nfs::race::SaveStartPosition_600540);
NFS_BIND_CODE(0x00600730, nfs::race::ChooseBossName_600730);
NFS_DIAGNOSTIC_CODE(0x00600730, nfs::race::ChooseBossName_600730);
NFS_BIND_CODE(0x00602200, nfs::race::StartLap_602200);
NFS_DIAGNOSTIC_CODE(0x00602200, nfs::race::StartLap_602200);
NFS_BIND_CODE(0x006032a0, nfs::race::StartRace_6032a0);
NFS_DIAGNOSTIC_CODE(0x006032a0, nfs::race::StartRace_6032a0);
NFS_BIND_CODE(0x00600660, nfs::race::GRacerInfo_StartCheckpoint);
NFS_DIAGNOSTIC_CODE(0x00600660, nfs::race::GRacerInfo_StartCheckpoint);
NFS_BIND_CODE(0x005e92e0, nfs::race::StepRacerRecord_5e92e0);
NFS_DIAGNOSTIC_CODE(0x005e92e0, nfs::race::StepRacerRecord_5e92e0);
NFS_BIND_CODE(0x00600210, nfs::race::StopTimers<0x1c>);
NFS_DIAGNOSTIC_CODE(0x00600210, nfs::race::StopTimers<0x1c>);
NFS_BIND_CODE(0x006002c0, nfs::race::StopTimers<0x1d>);
NFS_DIAGNOSTIC_CODE(0x006002c0, nfs::race::StopTimers<0x1d>);
NFS_BIND_CODE(0x00600370, nfs::race::StopTimers<0x1f>);
NFS_DIAGNOSTIC_CODE(0x00600370, nfs::race::StopTimers<0x1f>);
NFS_BIND_CODE(0x00600420, nfs::race::StopTimers<0x1e>);
NFS_DIAGNOSTIC_CODE(0x00600420, nfs::race::StopTimers<0x1e>);
