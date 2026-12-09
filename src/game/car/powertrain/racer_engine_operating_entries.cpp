#include "game/car/powertrain/engineracer.h"
#include "core/hook.h"
#include <cstdint>

namespace nfs::car {
namespace {
template<unsigned Offset>
EngineRacer* Owner(void* interface) {
    return reinterpret_cast<EngineRacer*>(
        reinterpret_cast<std::uintptr_t>(interface) - Offset);
}
__attribute__((noinline, noipa))
void BorrowSabotage(void* interface, volatile unsigned* word) {
    Owner<0x78>(interface)->Sabotage(*word);
}
__attribute__((noinline, noipa))
long double BorrowTorque(EngineRacer* engine, volatile unsigned* word) {
    return engine->EngineTorque(*word);
}
__attribute__((noinline, noipa))
int BorrowShift(EngineRacer* engine, EngineGearArguments* incoming) {
    return engine->ShiftPotential(*incoming);
}
__attribute__((noinline, noipa))
long double BorrowSpeedometer(EngineRacer* engine, EngineGearArguments* incoming) {
    return engine->CalculateSpeedometer(*incoming);
}
__attribute__((noinline, noipa))
void BorrowCharge(void* interface, volatile unsigned* word) {
    Owner<0x54>(interface)->ChargeNitrous(*word);
}
}  // namespace

// The five native bodies reload or overwrite the original S+4/S+8 cells
// around callbacks. Ordinary C++ methods receive those same borrowed words.
__attribute__((naked, noipa))
void NFS_THISCALL EngineRacer::SabotageEntry(void*, float) {
    asm volatile("lea 4(%%esp), %%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "add $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
                 "ret $4" : : "i"(&BorrowSabotage) : "memory");
}
__attribute__((naked, noipa))
long double NFS_THISCALL EngineRacer::EngineTorqueEntry(void*, unsigned) {
    asm volatile("lea 4(%%esp), %%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "add $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
                 "ret $4" : : "i"(&BorrowTorque) : "memory");
}
__attribute__((naked, noipa))
int NFS_THISCALL EngineRacer::ShiftPotentialEntry(void*, int, float) {
    asm volatile("lea 4(%%esp), %%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "add $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
                 "ret $8" : : "i"(&BorrowShift) : "memory");
}
__attribute__((naked, noipa))
long double NFS_THISCALL EngineRacer::CalculateSpeedometerEntry(void*, unsigned, unsigned) {
    asm volatile("lea 4(%%esp), %%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "add $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
                 "ret $8" : : "i"(&BorrowSpeedometer) : "memory");
}
__attribute__((naked, noipa))
void NFS_THISCALL EngineRacer::ChargeNitrousEntry(void*, float) {
    asm volatile("lea 4(%%esp), %%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "add $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
                 "ret $4" : : "i"(&BorrowCharge) : "memory");
}

long double NFS_THISCALL EngineRacer::HorsePowerEntry(void* self) {
    return Owner<0x54>(self)->HorsePower();
}
long double NFS_THISCALL EngineRacer::ReadSpeedometerEntry(void* self) {
    return Owner<0x4c>(self)->ReadSpeedometer();
}
long double NFS_THISCALL EngineRacer::ReadThrottleEntry(void* self) {
    return static_cast<EngineRacer*>(self)->ReadThrottle();
}
bool NFS_THISCALL EngineRacer::RequestSportShiftEntry(void* self, int gear) {
    return Owner<0x68>(self)->RequestSportShift(gear);
}
}  // namespace nfs::car

NFS_BIND_CODE(0x00691cb0, nfs::car::EngineRacer::HorsePowerEntry);
NFS_DIAGNOSTIC_CODE(0x00691cb0, nfs::car::EngineRacer::HorsePowerEntry);
NFS_BIND_CODE(0x00691ce0, nfs::car::EngineRacer::SabotageEntry);
NFS_DIAGNOSTIC_CODE(0x00691ce0, nfs::car::EngineRacer::SabotageEntry);
NFS_BIND_CODE(0x00691d40, nfs::car::EngineRacer::EngineTorqueEntry);
NFS_DIAGNOSTIC_CODE(0x00691d40, nfs::car::EngineRacer::EngineTorqueEntry);
NFS_BIND_CODE(0x00691f90, nfs::car::EngineRacer::ShiftPotentialEntry);
NFS_DIAGNOSTIC_CODE(0x00691f90, nfs::car::EngineRacer::ShiftPotentialEntry);
NFS_BIND_CODE(0x006920c0, nfs::car::EngineRacer::ShiftPotentialEntry);
NFS_DIAGNOSTIC_CODE(0x006920c0, nfs::car::EngineRacer::ShiftPotentialEntry);
NFS_BIND_CODE(0x00692540, nfs::car::EngineRacer::CalculateSpeedometerEntry);
NFS_DIAGNOSTIC_CODE(0x00692540, nfs::car::EngineRacer::CalculateSpeedometerEntry);
NFS_BIND_CODE(0x00692640, nfs::car::EngineRacer::ReadSpeedometerEntry);
NFS_DIAGNOSTIC_CODE(0x00692640, nfs::car::EngineRacer::ReadSpeedometerEntry);
NFS_BIND_CODE(0x00692eb0, nfs::car::EngineRacer::ReadThrottleEntry);
NFS_DIAGNOSTIC_CODE(0x00692eb0, nfs::car::EngineRacer::ReadThrottleEntry);
NFS_BIND_CODE(0x006a0470, nfs::car::EngineRacer::ChargeNitrousEntry);
NFS_DIAGNOSTIC_CODE(0x006a0470, nfs::car::EngineRacer::ChargeNitrousEntry);
NFS_BIND_CODE(0x006af600, nfs::car::EngineRacer::RequestSportShiftEntry);
NFS_DIAGNOSTIC_CODE(0x006af600, nfs::car::EngineRacer::RequestSportShiftEntry);
