#include "game/car/powertrain/engineracer.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {
namespace {
float Constant(unsigned address) {
    return *reinterpret_cast<const volatile float*>(address);
}
}  // namespace

unsigned EngineRacer::HasFrontDrivenAxle() {
    RacerTransmissionRecord* const record = transmissionRecord;
    long double share = record->frontLoad;
    asm volatile("" : "+t"(share) : : "memory");
    return share > Constant(NFS_AT(sharedFloatZero)) ? 1u : 0u;
}

unsigned EngineRacer::HasRearDrivenAxle() {
    RacerTransmissionRecord* const record = transmissionRecord;
    long double share = record->frontLoad;
    asm volatile("" : "+t"(share) : : "memory");
    return share < Constant(NFS_AT(sharedUnitAndBaseInterface)) ? 1u : 0u;
}

unsigned NFS_THISCALL EngineRacer::HasFrontDrivenAxleEntry(EngineRacer* engine) {
    return engine->HasFrontDrivenAxle();
}

unsigned NFS_THISCALL EngineRacer::HasRearDrivenAxleEntry(EngineRacer* engine) {
    return engine->HasRearDrivenAxle();
}
}  // namespace nfs::car

NFS_BIND_CODE(0x00691c30, nfs::car::EngineRacer::HasFrontDrivenAxleEntry);
NFS_DIAGNOSTIC_CODE(0x00691c30, nfs::car::EngineRacer::HasFrontDrivenAxleEntry);
NFS_BIND_CODE(0x00691c10, nfs::car::EngineRacer::HasRearDrivenAxleEntry);
NFS_DIAGNOSTIC_CODE(0x00691c10, nfs::car::EngineRacer::HasRearDrivenAxleEntry);
