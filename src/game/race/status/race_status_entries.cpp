#include "game/race/status/race_status.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::race {
void NFS_THISCALL FinalizeRaceStats_6021b0(void* self) {
    ::nfs::race::RaceStatus::FinalizeRaceStats(static_cast<::nfs::race::RaceStatus*>(self));
}
}
namespace nfs::race {
void NFS_THISCALL AddRacer_601f90(void* self, void* driver) {
    static_cast<::nfs::race::RaceStatus*>(self)->AddRacer(driver);
}
}
namespace nfs::race {
void NFS_THISCALL SetNextCheckpointPos_5fe660(void* self, void* trigger) {
    static_cast<::nfs::race::RaceStatus*>(self)->SetNextCheckpointPosition(trigger);
}
}
namespace nfs::race {
void NFS_THISCALL AwardBonusTime_5fe600(void* self, float bonus) {
    static_cast<::nfs::race::RaceStatus*>(self)->AwardBonusTime(bonus);
}
}
namespace nfs::race {
void NFS_THISCALL AddCheckpoint_5f5c20(void* self, unsigned value) {
    static_cast<::nfs::race::RaceStatus*>(self)->AddCheckpoint(value);
}
}
namespace nfs::race {
void NFS_THISCALL NotifyScriptWhenLoaded_5eea60(void* self) {
    static_cast<::nfs::race::RaceStatus*>(self)->NotifyScriptWhenLoaded();
}
}
namespace nfs::race {
int NFS_THISCALL IsLoading_5ed880(void* self) {
    return static_cast<::nfs::race::RaceStatus*>(self)->IsLoading();
}
}
namespace nfs::race {
void NFS_THISCALL StopMasterTimer_5e8ba0(void* self) {
    static_cast<::nfs::race::RaceStatus*>(self)->StopMasterTimer();
}
}
namespace nfs::race {
void NFS_THISCALL ClearRacers_5e30a0(void* self) {
    static_cast<::nfs::race::RaceStatus*>(self)->ClearRacers();
}
}
namespace nfs::race {
void NFS_THISCALL EnableBinBarriers_5e3020(void* self) {
    static_cast<::nfs::race::RaceStatus*>(self)->EnableBinBarriers();
}
}
namespace nfs::race {
void DisableBarriers_5dbf00() {
    ::nfs::race::RaceStatus::DisableBarriers();
}
}
namespace nfs::race {
void NFS_THISCALL StartMasterTimer_5fdff0(void* self) {
    static_cast<::nfs::race::RaceStatus*>(self)->StartMasterTimer();
}
}
namespace nfs::frontend {
long double NFS_THISCALL RemainingTime_5fe090(void* self) {
    return static_cast<::nfs::race::RaceStatus*>(self)->RemainingTime();
}
}
namespace nfs::race {
void NFS_THISCALL GRaceStatus_SetCheckpointTime(void* self, unsigned first, unsigned second,
                                   unsigned third, float value) {
    static_cast<::nfs::race::RaceStatus*>(self)->SetCheckpointTime(first, second, third, value);
}
}
namespace nfs::race {
void NFS_THISCALL GRaceStatus_SortCheckPointRankings(void* self) {
    static_cast<::nfs::race::RaceStatus*>(self)->SortCheckpointRankings();
}
}
namespace nfs::attrib {
void NFS_THISCALL SortAndRankRacers_5fde80(void* self) {
    static_cast<::nfs::race::RaceStatus*>(self)->SortStandings();
}
}

NFS_BIND_CODE(0x005dbf00, nfs::race::DisableBarriers_5dbf00);
NFS_DIAGNOSTIC_CODE(0x005dbf00, nfs::race::DisableBarriers_5dbf00);
NFS_BIND_CODE(0x005e3020, nfs::race::EnableBinBarriers_5e3020);
NFS_DIAGNOSTIC_CODE(0x005e3020, nfs::race::EnableBinBarriers_5e3020);
NFS_BIND_CODE(0x005e30a0, nfs::race::ClearRacers_5e30a0);
NFS_DIAGNOSTIC_CODE(0x005e30a0, nfs::race::ClearRacers_5e30a0);
NFS_BIND_CODE(0x005e8ba0, nfs::race::StopMasterTimer_5e8ba0);
NFS_DIAGNOSTIC_CODE(0x005e8ba0, nfs::race::StopMasterTimer_5e8ba0);
NFS_BIND_CODE(0x005ed880, nfs::race::IsLoading_5ed880);
NFS_DIAGNOSTIC_CODE(0x005ed880, nfs::race::IsLoading_5ed880);
NFS_BIND_CODE(0x005eea60, nfs::race::NotifyScriptWhenLoaded_5eea60);
NFS_DIAGNOSTIC_CODE(0x005eea60, nfs::race::NotifyScriptWhenLoaded_5eea60);
NFS_BIND_CODE(0x005f5c20, nfs::race::AddCheckpoint_5f5c20);
NFS_DIAGNOSTIC_CODE(0x005f5c20, nfs::race::AddCheckpoint_5f5c20);
NFS_BIND_CODE(0x005fe600, nfs::race::AwardBonusTime_5fe600);
NFS_DIAGNOSTIC_CODE(0x005fe600, nfs::race::AwardBonusTime_5fe600);
NFS_BIND_CODE(0x005fe660, nfs::race::SetNextCheckpointPos_5fe660);
NFS_DIAGNOSTIC_CODE(0x005fe660, nfs::race::SetNextCheckpointPos_5fe660);
NFS_BIND_CODE(0x00601f90, nfs::race::AddRacer_601f90);
NFS_DIAGNOSTIC_CODE(0x00601f90, nfs::race::AddRacer_601f90);
NFS_BIND_CODE(0x006021b0, nfs::race::FinalizeRaceStats_6021b0);
NFS_DIAGNOSTIC_CODE(0x006021b0, nfs::race::FinalizeRaceStats_6021b0);
NFS_BIND_CODE(0x005fdff0, nfs::race::StartMasterTimer_5fdff0);
NFS_DIAGNOSTIC_CODE(0x005fdff0, nfs::race::StartMasterTimer_5fdff0);
NFS_BIND_CODE(0x005fe090, nfs::frontend::RemainingTime_5fe090);
NFS_DIAGNOSTIC_CODE(0x005fe090, nfs::frontend::RemainingTime_5fe090);
NFS_BIND_CODE(0x005dc2f0, nfs::race::GRaceStatus_SetCheckpointTime);
NFS_DIAGNOSTIC_CODE(0x005dc2f0, nfs::race::GRaceStatus_SetCheckpointTime);
NFS_BIND_CODE(0x005dbd80, nfs::race::GRaceStatus_SortCheckPointRankings);
NFS_DIAGNOSTIC_CODE(0x005dbd80, nfs::race::GRaceStatus_SortCheckPointRankings);
NFS_BIND_CODE(0x005fde80, nfs::attrib::SortAndRankRacers_5fde80);
NFS_DIAGNOSTIC_CODE(0x005fde80, nfs::attrib::SortAndRankRacers_5fde80);

namespace nfs::race {
int NFS_THISCALL RaceStatus::ReadRacerCount(const RaceStatus* owner) {
    static_assert(offsetof(RaceStatus, racerCount) == 0x1958);
    return owner->racerCount;
}
}  // namespace nfs::race
NFS_BIND_CODE(0x005dbef0, nfs::race::RaceStatus::ReadRacerCount);
NFS_DIAGNOSTIC_CODE(0x005dbef0, nfs::race::RaceStatus::ReadRacerCount);
