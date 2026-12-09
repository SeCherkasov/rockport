#include "game/race/status/race_status.h"
#include "game/race/racers/racer_info.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::attrib {
void NFS_THISCALL GRaceStatus_MakeCatchUpData(void* self) {
    static_cast<::nfs::race::RaceStatus*>(self)->InitializeCatchUp();
}
}  // namespace nfs::attrib
NFS_BIND_CODE(0x005ffcc0, nfs::attrib::GRaceStatus_MakeCatchUpData);
NFS_DIAGNOSTIC_CODE(0x005ffcc0, nfs::attrib::GRaceStatus_MakeCatchUpData);
namespace nfs::attrib {
bool NFS_THISCALL GRaceStatus_ComputeCatchUpSkill(void* self, void* record,
                                      void* description, float* firstAnswer,
                                      float* secondAnswer, unsigned flag) {
    return ::nfs::race::RaceStatus::ComputeCatchUp(static_cast<::nfs::race::RaceStatus*>(self), record, description, firstAnswer, secondAnswer, flag);
}
}  // namespace nfs::attrib
NFS_BIND_CODE(0x005ff990, nfs::attrib::GRaceStatus_ComputeCatchUpSkill);
NFS_DIAGNOSTIC_CODE(0x005ff990, nfs::attrib::GRaceStatus_ComputeCatchUpSkill);
namespace nfs::attrib {
void NFS_THISCALL GRaceStatus_DetermineRaceLength(void* self) {
    static_cast<::nfs::race::RaceStatus*>(self)->DetermineRaceLength();
}
}  // namespace nfs::attrib
NFS_BIND_CODE(0x005fef30, nfs::attrib::GRaceStatus_DetermineRaceLength);
NFS_DIAGNOSTIC_CODE(0x005fef30, nfs::attrib::GRaceStatus_DetermineRaceLength);

namespace nfs::race {
long double NFS_THISCALL Rate_5e3390(void* self) {
    return static_cast<const RacerInfo*>(self)->AverageSpeed();
}
}
NFS_BIND_CODE(0x005e3390, nfs::race::Rate_5e3390);
NFS_DIAGNOSTIC_CODE(0x005e3390, nfs::race::Rate_5e3390);

namespace nfs::race {
void NFS_THISCALL ParseArrays_5e8e20(void* self, void* first, void* second) {
    static_cast<RaceStatus*>(self)->ReadCatchUpCurves(static_cast<const char*>(first), static_cast<const char*>(second));
}
}
NFS_BIND_CODE(0x005e8e20, nfs::race::ParseArrays_5e8e20);
NFS_DIAGNOSTIC_CODE(0x005e8e20, nfs::race::ParseArrays_5e8e20);
