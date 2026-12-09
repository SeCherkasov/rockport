#include "game/car/powertrain/enginetraffic.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"
#include <cstdint>

namespace nfs::car {
namespace {
__attribute__((noinline, noipa))
long double BorrowBraking(EngineTraffic* engine, TrafficBrakeArguments* words) {
    return engine->BrakingTorque(*words);
}
}  // namespace
template <volatile float TrafficEngineRecord::* Value>
float NFS_THISCALL ReadTrafficEngineRpm(const sim::RegisteredInterface* face) {
    static_assert(offsetof(EngineTraffic, simulationRecord) - offsetof(EngineTraffic, torqueListener) == 0x88);
    const auto* engine = reinterpret_cast<const EngineTraffic*>(
        reinterpret_cast<const unsigned char*>(face) - offsetof(EngineTraffic, torqueListener));
    return engine->simulationRecord->*Value;
}

template <std::size_t FieldOffset>
__attribute__((naked, noipa))
float NFS_THISCALL ReadTrafficTorqueFloat(const sim::RegisteredInterface*) {
    constexpr auto offset = FieldOffset - offsetof(EngineTraffic, torqueListener);
    asm volatile("flds %c0(%%ecx)\n\tret" : : "i"(offset));
}

__attribute__((naked, noipa))
float NFS_THISCALL ReadTrafficShiftDriveTorque(const sim::RegisteredInterface*) {
    constexpr auto offset = offsetof(EngineTraffic, driveTorque) - offsetof(EngineTraffic, shiftListener);
    asm volatile("flds %c0(%%ecx)\n\tret" : : "i"(offset));
}

__attribute__((naked, noipa))
unsigned char NFS_THISCALL ReadTrafficRpmLimited(const EngineTraffic*) {
    constexpr auto offset = offsetof(EngineTraffic, rpmLimited);
    asm volatile("movb %c0(%%ecx),%%al\n\tret" : : "i"(offset) : "eax");
}

// Default byte replies for the traffic engine torque interface.
__attribute__((naked, noipa)) bool NFS_THISCALL TrafficTorqueSlot8(sim::RegisteredInterface*) {
    asm volatile("xorb %%al, %%al\n\tret" ::: "eax", "cc");
}

__attribute__((naked, noipa)) bool NFS_THISCALL TrafficTorqueSlot11(sim::RegisteredInterface*) {
    asm volatile("xorb %%al, %%al\n\tret" ::: "eax", "cc");
}

// Native torque slot 10 loads the shared unit float directly into ST(0).
__attribute__((naked, noipa)) float NFS_THISCALL TrafficTorqueSlot10(
    const sim::RegisteredInterface*) {
    asm volatile("flds %0\n\tret"
                 :: "m"(*reinterpret_cast<const volatile float*>(NFS_AT(sharedUnitAndBaseInterface))));
}

__attribute__((naked, noipa)) unsigned NFS_THISCALL TrafficEngineDefaultSlot12(
    const EngineTraffic*) {
    asm volatile("xorl %%eax, %%eax\n\tret" ::: "eax", "cc");
}

long double NFS_THISCALL EngineTraffic::HorsePowerEntry(void* self) {
    auto* const engine = reinterpret_cast<EngineTraffic*>(
        reinterpret_cast<std::uintptr_t>(self) - 0x54u);
    return engine->HorsePower();
}
long double NFS_THISCALL EngineTraffic::TorquePointEntry(void* self, unsigned rpm) {
    return static_cast<EngineTraffic*>(self)->TorquePoint(rpm);
}
// Native publishes count/index/sample/result into the original second formal
// and reloads the first formal only after array/default callbacks.
__attribute__((naked, noipa))
long double NFS_THISCALL EngineTraffic::BrakingTorqueEntry(void*, unsigned, unsigned) {
    asm volatile("lea 4(%%esp), %%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "add $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
                 "ret $8" : : "i"(&BorrowBraking) : "memory");
}
long double NFS_THISCALL EngineTraffic::ReadSpeedometerEntry(void* self) {
    auto* const engine = reinterpret_cast<EngineTraffic*>(
        reinterpret_cast<std::uintptr_t>(self) - 0x4cu);
    return engine->ReadSpeedometer();
}
int NFS_THISCALL EngineTraffic::LastGearIndex(const AutomaticTransmission* transmission) {
    const auto* const engine = reinterpret_cast<const EngineTraffic*>(
        reinterpret_cast<std::uintptr_t>(transmission) - offsetof(EngineTraffic, transmission));
    return static_cast<int>(engine->transmissionRecord->gearRatios.Count()) - 1;
}
}  // namespace nfs::car
NFS_BIND_CODE(0x006a2d60, nfs::car::EngineTraffic::HorsePowerEntry);
NFS_DIAGNOSTIC_CODE(0x006a2d60, nfs::car::EngineTraffic::HorsePowerEntry);
NFS_BIND_CODE(0x00693410, nfs::car::EngineTraffic::TorquePointEntry);
NFS_DIAGNOSTIC_CODE(0x00693410, nfs::car::EngineTraffic::TorquePointEntry);
NFS_BIND_CODE(0x006a2ff0, nfs::car::EngineTraffic::BrakingTorqueEntry);
NFS_DIAGNOSTIC_CODE(0x006a2ff0, nfs::car::EngineTraffic::BrakingTorqueEntry);
NFS_BIND_CODE(0x00693510, nfs::car::EngineTraffic::ReadSpeedometerEntry);
NFS_DIAGNOSTIC_CODE(0x00693510, nfs::car::EngineTraffic::ReadSpeedometerEntry);
NFS_BIND_CODE(0x006b0290, nfs::car::EngineTraffic::LastGearIndex);
NFS_DIAGNOSTIC_CODE(0x006b0290, nfs::car::EngineTraffic::LastGearIndex);

NFS_BIND_CODE(0x006a2d30, nfs::car::ReadTrafficEngineRpm<&nfs::car::TrafficEngineRecord::brakingStartRpm>);
NFS_DIAGNOSTIC_CODE(0x006a2d30, nfs::car::ReadTrafficEngineRpm<&nfs::car::TrafficEngineRecord::brakingStartRpm>);
NFS_BIND_CODE(0x006a2d40, nfs::car::ReadTrafficEngineRpm<&nfs::car::TrafficEngineRecord::redlineRpm>);
NFS_DIAGNOSTIC_CODE(0x006a2d40, nfs::car::ReadTrafficEngineRpm<&nfs::car::TrafficEngineRecord::redlineRpm>);
NFS_BIND_CODE(0x006a2d50, nfs::car::ReadTrafficEngineRpm<&nfs::car::TrafficEngineRecord::idleRpm>);
NFS_DIAGNOSTIC_CODE(0x006a2d50, nfs::car::ReadTrafficEngineRpm<&nfs::car::TrafficEngineRecord::idleRpm>);

NFS_BIND_CODE(0x006a2bc0, nfs::car::TrafficTorqueSlot8);
NFS_DIAGNOSTIC_CODE(0x006a2bc0, nfs::car::TrafficTorqueSlot8);

NFS_BIND_CODE(0x006a2bd0, nfs::car::TrafficTorqueSlot11);
NFS_DIAGNOSTIC_CODE(0x006a2bd0, nfs::car::TrafficTorqueSlot11);

NFS_BIND_CODE(0x006a2c00, nfs::car::TrafficTorqueSlot10);
NFS_DIAGNOSTIC_CODE(0x006a2c00, nfs::car::TrafficTorqueSlot10);

NFS_BIND_CODE(0x006a2c50, nfs::car::TrafficEngineDefaultSlot12);
NFS_DIAGNOSTIC_CODE(0x006a2c50, nfs::car::TrafficEngineDefaultSlot12);

NFS_BIND_CODE(0x006a2b90, nfs::car::ReadTrafficTorqueFloat<offsetof(nfs::car::EngineTraffic, displayRpm)>);
NFS_DIAGNOSTIC_CODE(0x006a2b90, nfs::car::ReadTrafficTorqueFloat<offsetof(nfs::car::EngineTraffic, displayRpm)>);

NFS_BIND_CODE(0x006a2ba0, nfs::car::ReadTrafficTorqueFloat<offsetof(nfs::car::EngineTraffic, boostCeilingRpm)>);
NFS_DIAGNOSTIC_CODE(0x006a2ba0, nfs::car::ReadTrafficTorqueFloat<offsetof(nfs::car::EngineTraffic, boostCeilingRpm)>);

NFS_BIND_CODE(0x006933f0, nfs::car::ReadTrafficTorqueFloat<offsetof(nfs::car::EngineTraffic, maxInductedPower)>);
NFS_DIAGNOSTIC_CODE(0x006933f0, nfs::car::ReadTrafficTorqueFloat<offsetof(nfs::car::EngineTraffic, maxInductedPower)>);

NFS_BIND_CODE(0x006a2c90, nfs::car::ReadTrafficShiftDriveTorque);
NFS_DIAGNOSTIC_CODE(0x006a2c90, nfs::car::ReadTrafficShiftDriveTorque);

NFS_BIND_CODE(0x006a2c10, nfs::car::ReadTrafficRpmLimited);
NFS_DIAGNOSTIC_CODE(0x006a2c10, nfs::car::ReadTrafficRpmLimited);
