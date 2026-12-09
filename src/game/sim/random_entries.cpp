#include "game/sim/random.h"
#include "core/hook.h"
#include "core/preserve.h"

namespace nfs::sim {
void* NFS_THISCALL InitializeRandom(void* storage) { return SimulationRandom::Initialize(storage); }
void* Sim_GetRandom() { return &SimulationRandom::Shared(); }
namespace detail {
unsigned RandomNext(SimulationRandom* stream) { return stream->Next(); }
long double RandomUnit(SimulationRandom* stream, unsigned* drawn) { return stream->UnitResult(*drawn); }
long double RandomFloatRange(SimulationRandom* stream, const float* range, unsigned* drawn) { return stream->FloatRangeArgument(*range, drawn); }
int RandomIntegerRange(SimulationRandom* stream, const int* range) { return stream->IntegerRangeArgument(*range); }
void NFS_THISCALL ResetRandom(void* stream) { static_cast<SimulationRandom*>(stream)->Reset(); }
}  // namespace detail
}  // namespace nfs::sim
namespace nfs::ai {
// The native generator retains ECX and EDX. The range
// bridges pass the original argument address, never a copied range value.
__attribute__((naked)) unsigned NFS_THISCALL NextValue_627320(void*) {
    asm volatile("push %%edx\n\tpush %%ecx\n\tpush %%ecx\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tpop %%ecx\n\tpop %%edx\n\tret"
                 :: "i"(&sim::detail::RandomNext));
}
// Unit/FloatRange overwrite their saved ECX cell with the draw, then pop it.
__attribute__((naked)) long double NFS_THISCALL RandomUnit_402850(void*) {
    asm volatile("push %%edx\n\tpush %%ecx\n\tmov %%esp,%%eax\n\t"
                 "push %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
                 "lea 8(%%esp),%%esp\n\tmov (%%esp),%%eax\n\tpop %%ecx\n\tpop %%edx\n\tret"
                 :: "i"(&sim::detail::RandomUnit));
}
__attribute__((naked)) long double NFS_THISCALL FloatRange_402870(void*, float) {
    asm volatile("push %%edx\n\tpush %%ecx\n\tmov %%esp,%%edx\n\t"
                 "lea 12(%%esp),%%eax\n\tpush %%edx\n\tpush %%eax\n\t"
                 "push %%ecx\n\tcall %P0\n\tlea 12(%%esp),%%esp\n\t"
                 "mov (%%esp),%%eax\n\tpop %%ecx\n\tpop %%edx\n\tret $4"
                 :: "i"(&sim::detail::RandomFloatRange));
}
__attribute__((naked)) int NFS_THISCALL RandomRange_402890(void*, int) {
    asm volatile("push %%edx\n\tpush %%ecx\n\tlea 12(%%esp),%%eax\n\t"
                 "push %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
                 "lea 8(%%esp),%%esp\n\tpop %%ecx\n\tpop %%edx\n\tret $4"
                 :: "i"(&sim::detail::RandomIntegerRange));
}
}  // namespace nfs::ai
namespace nfs::sweep23 {
NFS_KEEP_ECX_THISCALL_R(0, void, SimRandom_Reset, (void*), sim::detail::ResetRandom)
}
NFS_BIND_CODE(0x006272f0, nfs::sim::InitializeRandom);
NFS_DIAGNOSTIC_CODE(0x006272f0, nfs::sim::InitializeRandom);
NFS_BIND_CODE(0x00627320, nfs::ai::NextValue_627320);
NFS_DIAGNOSTIC_CODE(0x00627320, nfs::ai::NextValue_627320);
NFS_BIND_CODE(0x00633e70, nfs::sweep23::SimRandom_Reset);
NFS_DIAGNOSTIC_CODE(0x00633e70, nfs::sweep23::SimRandom_Reset);
NFS_BIND_CODE(0x006ed200, nfs::sim::Sim_GetRandom);
NFS_DIAGNOSTIC_CODE(0x006ed200, nfs::sim::Sim_GetRandom);
NFS_BIND_CODE(0x00402850, nfs::ai::RandomUnit_402850);
NFS_DIAGNOSTIC_CODE(0x00402850, nfs::ai::RandomUnit_402850);
NFS_BIND_CODE(0x00402870, nfs::ai::FloatRange_402870);
NFS_DIAGNOSTIC_CODE(0x00402870, nfs::ai::FloatRange_402870);
NFS_BIND_CODE(0x00402890, nfs::ai::RandomRange_402890);
NFS_DIAGNOSTIC_CODE(0x00402890, nfs::ai::RandomRange_402890);
