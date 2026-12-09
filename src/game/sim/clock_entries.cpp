#include "game/sim/clock.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::dead {
void AdvanceWorldTime() { sim::WorldClock::Advance(); }
void PrepareWorldTimestep(unsigned value) { sim::WorldClock::PrepareEncoded(value); }
void Sim_StartProfile() { sim::SimulationClock::ResetFrameProfile(); }
}
namespace nfs::math {
float LoadGlobal9885d8() { return sim::SimulationClock::ElapsedSeconds(); }
}
NFS_BIND_CODE(0x00654090, nfs::dead::PrepareWorldTimestep);
NFS_DIAGNOSTIC_CODE(0x00654090, nfs::dead::PrepareWorldTimestep);
NFS_BIND_CODE(0x006540b0, nfs::dead::AdvanceWorldTime);
NFS_DIAGNOSTIC_CODE(0x006540b0, nfs::dead::AdvanceWorldTime);
NFS_BIND_CODE(0x006ed430, nfs::dead::Sim_StartProfile);
NFS_DIAGNOSTIC_CODE(0x006ed430, nfs::dead::Sim_StartProfile);
NFS_BIND_CODE(0x006e8de0, nfs::math::LoadGlobal9885d8);
NFS_DIAGNOSTIC_CODE(0x006e8de0, nfs::math::LoadGlobal9885d8);

namespace nfs::sweep12 {
#if defined(__x86_64__)
float Sim_GetTimeStep() { return sim::SimulationClock::StepSeconds(); }
#else
// The float result leaves ST0; the loaded owner stays in EAX. ECX/EDX are
// caller scratch in C++, but the original leaf leaves both untouched.
__attribute__((naked)) float Sim_GetTimeStep() {
    asm volatile("push %%edx\n\tpush %%ecx\n\tcall %P0\n\t"
                 "pop %%ecx\n\tpop %%edx\n\tret"
                 :: "i"(&sim::SimulationClock::StepSeconds));
}
#endif
}
NFS_BIND_CODE(0x006e8da0, nfs::sweep12::Sim_GetTimeStep);
NFS_DIAGNOSTIC_CODE(0x006e8da0, nfs::sweep12::Sim_GetTimeStep);
