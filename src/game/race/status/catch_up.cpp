#if !defined(__x86_64__)
#include "game/race/parameters/race_parameters.h"
#include "game/race/status/catch_up_runtime.h"
#include "game/race/status/race_status.h"
#include "core/original.h"
#include "game/attrib/original_data/objects.h"

namespace nfs::race {
namespace {
unsigned char OverrideCurve(const void* subject) {
    return static_cast<const RaceParameters*>(subject)->CatchUpOverride();
}
unsigned char OverrideOpponents(const void* subject) {
    return static_cast<const RaceParameters*>(subject)->OverrideOpponents();
}
unsigned char Enabled(const void* subject) {
    return static_cast<const RaceParameters*>(subject)->CatchUpEnabled();
}
int Band(const void* subject) {
    return static_cast<const RaceParameters*>(subject)->BandIndex();
}
constexpr CatchUpQueries kQueries{OverrideCurve, OverrideOpponents, Enabled, Band};
}
// 0x005FF990: retain the original race-state and settings providers.
CatchUpRuntime BindCatchUpRuntime(RaceStatus& status) {
    return {status.mode, status.parameters, status.catchUp,
        reinterpret_cast<const float*>(NFS_AT(rdata_008A37D8)), kQueries};
}
bool RaceStatus::ComputeCatchUp(RaceStatus* status, void* speed, void* tuning,
                                float* first, float* second, unsigned flag) {
    return race::ComputeCatchUp(BindCatchUpRuntime(*status), *static_cast<const CatchUpSpeed*>(speed),
        *static_cast<const CatchUpTuning*>(tuning), first, second, flag);
}
} // namespace nfs::race
#endif
