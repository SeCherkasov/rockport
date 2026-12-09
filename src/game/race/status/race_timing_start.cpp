#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/net/sessions/online_manager_storage.h"
#include "game/race/parameters/race_parameters.h"
#include "game/sim/clock.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/race/status/race_status.h"
#include "core/original_data/shared/objects.h"

// GRaceStatus (zGameplay.obj): starting the master timer; belongs next to
// race/gracestatus.cpp, where StopMasterTimer (0x005E8BA0) is.

namespace nfs::race {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// One `fstp` of the original into four bytes.
inline float Narrow(long double value) {
    volatile float slot = static_cast<float>(value);
    return slot;
}

}  // namespace

// 0x005FCD20 GRaceParameters::GetStartTime: thiscall, bare `ret`; the
// answer on the x87 stack.
// 0x00735620: thiscall, bare `ret`; a byte answer in al.
using Online5fdff0Fn = bool NFS_THISCALL(void* self);
// 0x006E8DE0 Sim::GetTime: cdecl, no stack words; the answer on the x87
// stack.
using Time5fdff0Fn = float();

// 0x005FDFF0, 149 bytes. GRaceStatus::StartMasterTimer (reference name).
// The start is the race parameters' (+0x1968) start time, stored to a
// stack float, or zero without parameters. When the object at 0x009B0FA0
// answers true (0x00735620), +0x1974 takes Sim::GetTime less the words at
// 0x009B0FDC and 0x008959E4 at full width, else the start. +0x1970 takes
// the time; then, if the timer already runs (+0x1978), +0x1974 takes the
// time less +0x1970 plus +0x1974 at full width, else +0x1974 goes through
// the coprocessor onto itself. +0x1970 takes the time once more and the
// timer is marked running. Thiscall, bare `ret`.
void RaceStatus::StartMasterTimer() {
    const auto* const parameters = static_cast<const RaceParameters*>(this->parameters);
    float start;
    if (parameters != nullptr) {
        start = Narrow(
            parameters->StartTime());
    } else {
        start = 0.0f;
    }
    if (::nfs::CodeAt<Online5fdff0Fn>(0x00735620u)(
            reinterpret_cast<void*>(NFS_AT(onlineManagerStorage)))) {
        const long double now = ::nfs::sim::SimulationClock::ElapsedSeconds();
        masterTimer.accumulated = Narrow(now - NFS_OBJ(onlineManagerStorage, .field_34[2]) -
                                         NFS_OBJ(sharedFloat3));
    } else {
        masterTimer.accumulated = start;
    }
    masterTimer.startedAt =
        Narrow(::nfs::sim::SimulationClock::ElapsedSeconds());
    if (masterTimer.running != 0) {
        const long double now = ::nfs::sim::SimulationClock::ElapsedSeconds();
        masterTimer.accumulated = Narrow(now - masterTimer.startedAt +
                                         masterTimer.accumulated);
    } else {
        masterTimer.accumulated =
            Narrow(static_cast<long double>(masterTimer.accumulated));
    }
    masterTimer.startedAt =
        Narrow(::nfs::sim::SimulationClock::ElapsedSeconds());
    masterTimer.running = 1;
}

}  // namespace nfs::race
