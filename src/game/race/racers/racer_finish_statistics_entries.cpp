#include "game/race/racers/racer_info.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::race {
// 6007B0: receiver in ECX on PE, no physical arguments, native RET0.
// The sole caller does not consume a register return.
void NFS_THISCALL FinalizeRaceStatistics_6007b0(void* self) {
    static_cast<RacerInfo*>(self)->FinalizeRaceStatistics();
}
}  // namespace nfs::race

NFS_BIND_CODE(0x006007b0, nfs::race::FinalizeRaceStatistics_6007b0);
NFS_DIAGNOSTIC_CODE(0x006007b0, nfs::race::FinalizeRaceStatistics_6007b0);
