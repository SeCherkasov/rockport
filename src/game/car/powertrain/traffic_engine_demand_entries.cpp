#include "game/car/powertrain/enginetraffic.h"
#include "core/hook.h"
#include <cstdint>

namespace nfs::car {
namespace {
__attribute__((noinline, noipa))
void BorrowDemand(void* interface, volatile unsigned* word) {
    auto* const engine = reinterpret_cast<EngineTraffic*>(
        reinterpret_cast<std::uintptr_t>(interface) - 0x54u);
    engine->ChooseGearForDemand(*word);
}
}  // namespace
void NFS_THISCALL EngineTraffic::ResetEntry(void* self) {
    static_cast<EngineTraffic*>(self)->Reset();
}
// Native demand is reloaded from the original incoming word after both wheel
// calls and after array callbacks; retain that same physical S+4 cell.
__attribute__((naked, noipa))
void NFS_THISCALL EngineTraffic::ChooseGearForDemandEntry(void*, float) {
    asm volatile("lea 4(%%esp), %%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "add $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
                 "ret $4" : : "i"(&BorrowDemand) : "memory");
}
}  // namespace nfs::car
NFS_BIND_CODE(0x006a2df0, nfs::car::EngineTraffic::ResetEntry);
NFS_DIAGNOSTIC_CODE(0x006a2df0, nfs::car::EngineTraffic::ResetEntry);
NFS_BIND_CODE(0x006a2e30, nfs::car::EngineTraffic::ChooseGearForDemandEntry);
NFS_DIAGNOSTIC_CODE(0x006a2e30, nfs::car::EngineTraffic::ChooseGearForDemandEntry);
