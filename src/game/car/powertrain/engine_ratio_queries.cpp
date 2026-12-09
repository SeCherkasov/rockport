#if defined(__i386__)
#include "game/car/powertrain/engineracer.h"
#include "game/car/powertrain/enginetraffic.h"
#include "game/car/powertrain/enginespline.h"
#include "core/hook.h"

namespace nfs::car {

long double EngineRacer::GearRatio(const volatile unsigned& index) {
    RacerTransmissionRecord* const held = transmissionRecord;
    return TransmissionRatioArray::Read(&held->ratioTables.gearRatios, index);
}
long double EngineRacer::GearTorqueScale(const volatile unsigned& index) {
    RacerTransmissionRecord* const held = transmissionRecord;
    return TransmissionRatioArray::Read(&held->ratioTables.torqueScales, index);
}
long double EngineTraffic::GearRatio(const volatile unsigned& index) {
    TrafficTransmissionRecord* const held = transmissionRecord;
    return TransmissionRatioArray::Read(&held->ratioTables.gearRatios, index);
}
long double EngineTraffic::GearTorqueScale(const volatile unsigned& index) {
    TrafficTransmissionRecord* const held = transmissionRecord;
    return TransmissionRatioArray::Read(&held->ratioTables.torqueScales, index);
}
long double EngineSpline::GearRatio(const volatile unsigned& index) {
    SplineDifferentialState* const held = differentialState;
    return TransmissionRatioArray::Read(&held->ratioTables.gearRatios, index);
}

// Native ArrayGetCount precedes the incoming index load. A value-taking C++
// forwarding wrapper would copy that cell before the call instead.
#define NFS_ENGINE_RATIO_ENTRY(Engine, Operation) \
namespace { \
__attribute__((noinline, noipa, force_align_arg_pointer)) \
long double Borrow##Engine##Operation(Engine* engine, const volatile unsigned* index) { \
    return engine->Operation(*index); \
} \
} \
__attribute__((naked, noipa)) \
long double NFS_THISCALL Engine::Operation##Entry(Engine*, unsigned) { \
    asm volatile("lea 4(%%esp), %%eax\n\t" \
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t" \
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t" \
                 "call %P0\n\t" \
                 "add $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t" \
                 "ret $4" : : "i"(&Borrow##Engine##Operation) : "memory"); \
}
NFS_ENGINE_RATIO_ENTRY(EngineRacer, GearRatio)
NFS_ENGINE_RATIO_ENTRY(EngineRacer, GearTorqueScale)
NFS_ENGINE_RATIO_ENTRY(EngineTraffic, GearRatio)
NFS_ENGINE_RATIO_ENTRY(EngineTraffic, GearTorqueScale)
NFS_ENGINE_RATIO_ENTRY(EngineSpline, GearRatio)
#undef NFS_ENGINE_RATIO_ENTRY
}  // namespace nfs::car

NFS_BIND_CODE(0x00691ac0, nfs::car::EngineRacer::GearRatioEntry);
NFS_DIAGNOSTIC_CODE(0x00691ac0, nfs::car::EngineRacer::GearRatioEntry);
NFS_BIND_CODE(0x00691af0, nfs::car::EngineRacer::GearTorqueScaleEntry);
NFS_DIAGNOSTIC_CODE(0x00691af0, nfs::car::EngineRacer::GearTorqueScaleEntry);
NFS_BIND_CODE(0x006a29b0, nfs::car::EngineTraffic::GearRatioEntry);
NFS_DIAGNOSTIC_CODE(0x006a29b0, nfs::car::EngineTraffic::GearRatioEntry);
NFS_BIND_CODE(0x006a29e0, nfs::car::EngineTraffic::GearTorqueScaleEntry);
NFS_DIAGNOSTIC_CODE(0x006a29e0, nfs::car::EngineTraffic::GearTorqueScaleEntry);
NFS_BIND_CODE(0x006a0ef0, nfs::car::EngineSpline::GearRatioEntry);
NFS_DIAGNOSTIC_CODE(0x006a0ef0, nfs::car::EngineSpline::GearRatioEntry);

#endif
