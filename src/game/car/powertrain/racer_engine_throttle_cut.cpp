#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/car/powertrain/engineracer.h"
#include "game/attrib/database/attribute_entries.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"
#include <cstddef>

namespace nfs::math {
float Clamp_401d70(float value, float low, float high);
}

namespace nfs::car {
namespace {

// The launch-cut array is an independent view of the existing engine record.
// Other RPM limits and their accepted consumers retain their own typed view.
struct __attribute__((may_alias)) LaunchCutRecord {
    unsigned char unk_00[0x2c];
    attrib::Array limits;
    volatile float threshold;
    volatile float spread;
};
struct LaunchCutPort;
struct LaunchCutTable {
    void* unk_00;
    int NFS_THISCALL (*currentGear)(LaunchCutPort*);
    void* unk_08[4];
    long double NFS_THISCALL (*rpm)(LaunchCutPort*);
};
struct __attribute__((may_alias)) LaunchCutPort {
    LaunchCutTable* volatile table;
};
struct __attribute__((may_alias)) RawWord { volatile unsigned bits; };
static_assert(offsetof(LaunchCutRecord, limits) == 0x2c);
static_assert(offsetof(LaunchCutRecord, threshold) == 0x34);
static_assert(offsetof(LaunchCutRecord, spread) == 0x38);
static_assert(offsetof(LaunchCutTable, currentGear) == 4);
static_assert(offsetof(LaunchCutTable, rpm) == 0x18);
static_assert(offsetof(EngineRacer, gearbox) == 0x4c);
static_assert(offsetof(EngineRacer, throttle) == 0x8c);
static_assert(offsetof(EngineRacer, rpmLimits) == 0x14c);

const volatile float& Constant(unsigned address) {
    return *reinterpret_cast<const volatile float*>(address);
}

bool PublishPositiveLimit(long double value, volatile float& rounded) {
    unsigned short status;
    // Native692885/C4 first publishes F32, then compares the retained wide
    // value using FCOM's unordered/invalid behavior, not a rounded reload.
    asm volatile("fsts %0\n\tfcoms %3\n\tfnstsw %%ax"
                 : "=m"(rounded), "=a"(status)
                 : "t"(value), "m"(Constant(NFS_AT(sharedFloatZero)))
                 : "memory");
    return (status & 0x4100u) == 0;
}
bool RpmAboveThreshold(long double rpm, const volatile float& threshold) {
    unsigned short status;
    asm volatile("fcoms %2\n\tfnstsw %%ax"
                 : "=a"(status) : "t"(rpm), "m"(threshold) : "memory");
    return (status & 0x4100u) == 0;
}

// Own raw call seam: three original F32 words, wide physical ST0 reply.
// The accepted clamp consumes the same cdecl packet; it is not reimplemented.
__attribute__((naked, noipa)) long double
ClampThrottleShareRaw(unsigned, unsigned, unsigned) {
    asm volatile("jmp %P0" : : "i"(&math::Clamp_401d70) : "memory");
}
}  // namespace

bool EngineRacer::ReadLaunchCutLimit(unsigned index, volatile float& rounded) {
    auto* record = reinterpret_cast<LaunchCutRecord*>(rpmLimits);
    // Native holds this record across ArrayGetCount/DefaultValuePtr, but
    // reloads the owner's record for the second limit after the first gate.
    asm volatile("" : "+r"(record) : : "memory");
    const unsigned count = attrib::ArrayGetCount(&record->limits);
    const volatile float* source;
    if (index < count) {
        source = index == 0 ? &record->threshold : &record->spread;
    } else {
        source = static_cast<const float*>(attrib::DefaultValuePtr(4));
    }
    const long double scaled = static_cast<long double>(*source) *
                              Constant(NFS_AT(sharedMetresPerSecondPerMilePerHour));
    return PublishPositiveLimit(scaled, rounded);
}

void EngineRacer::ApplyLaunchThrottleFade(const volatile float& threshold,
                                         const volatile float& spread) {
    auto& port = *reinterpret_cast<LaunchCutPort*>(&gearbox);
    const long double rpm = port.table->rpm(&port);
    if (!RpmAboveThreshold(rpm, threshold)) return;
    volatile float share = (rpm - threshold) / spread;
    const unsigned shareBits = reinterpret_cast<const volatile RawWord*>(&share)->bits;
    const long double clamped = ClampThrottleShareRaw(shareBits, 0u, 0x3f800000u);
    // Native reads throttle only after the clamp, then makes one F32 store.
    throttle = (Constant(NFS_AT(sharedUnitAndBaseInterface)) - clamped) * throttle;
}

void EngineRacer::CutLaunchThrottle() {
    auto& port = *reinterpret_cast<LaunchCutPort*>(&gearbox);
    // Slot+4 is current gear; the gear-count method is the different slot+8.
    if (port.table->currentGear(&port) <= 1) return;
    volatile float threshold;
    if (!ReadLaunchCutLimit(0, threshold)) return;
    volatile float spread;
    if (!ReadLaunchCutLimit(1, spread)) return;
    ApplyLaunchThrottleFade(threshold, spread);
}

void NFS_THISCALL EngineRacer::CutLaunchThrottleEntry(void* self) {
    static_cast<EngineRacer*>(self)->CutLaunchThrottle();
}
}  // namespace nfs::car

NFS_BIND_CODE(0x00692840, nfs::car::EngineRacer::CutLaunchThrottleEntry);
NFS_DIAGNOSTIC_CODE(0x00692840, nfs::car::EngineRacer::CutLaunchThrottleEntry);
