#include "game/car/powertrain/engineracer.h"
#include "core/hook.h"

namespace nfs::car {
namespace {
__attribute__((noinline, noipa))
long double BorrowRatio(EngineRacer* self, EngineGearArguments* incoming) {
    return self->RatioChange(*incoming);
}
__attribute__((noinline, noipa))
long double BorrowRPM(EngineRacer* self, EngineGearArguments* incoming) {
    return self->GuessRPM(*incoming);
}
__attribute__((noinline, noipa))
int BorrowGear(EngineRacer* self, volatile int* incoming) {
    return self->SelectGear(*incoming);
}
}

// Both native bodies overwrite original S+4/S+8 before later reads/calls.
// These fronts pass those same cells, preserving the public RET8 contract.
__attribute__((naked, noipa))
long double NFS_THISCALL EngineRacer::RatioChangeEntry(void*, int, int) {
    asm volatile("lea 4(%%esp), %%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "add $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
                 "ret $8" : : "i"(&BorrowRatio) : "memory");
}
__attribute__((naked, noipa))
long double NFS_THISCALL EngineRacer::GuessRPMEntry(void*, unsigned, int) {
    asm volatile("lea 4(%%esp), %%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "add $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
                 "ret $8" : : "i"(&BorrowRPM) : "memory");
}
__attribute__((naked, noipa))
int NFS_THISCALL EngineRacer::SelectGearEntry(void*, int) {
    asm volatile("lea 4(%%esp), %%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "add $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
                 "ret $4" : : "i"(&BorrowGear) : "memory");
}
}

NFS_BIND_CODE(0x00691b30, nfs::car::EngineRacer::RatioChangeEntry);
NFS_DIAGNOSTIC_CODE(0x00691b30, nfs::car::EngineRacer::RatioChangeEntry);
NFS_BIND_CODE(0x00691da0, nfs::car::EngineRacer::GuessRPMEntry);
NFS_DIAGNOSTIC_CODE(0x00691da0, nfs::car::EngineRacer::GuessRPMEntry);
NFS_BIND_CODE(0x006920d0, nfs::car::EngineRacer::SelectGearEntry);
NFS_DIAGNOSTIC_CODE(0x006920d0, nfs::car::EngineRacer::SelectGearEntry);
