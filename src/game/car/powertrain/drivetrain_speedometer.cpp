#include "core/original_data/shared/audio_frontend_mixed_scalars.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/car/powertrain/drivetrain_speedometer.h"

#include "game/attrib/collections/array.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/attrib/database/attribute_entries.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

#include <bit>

namespace nfs::car {
namespace {
struct __attribute__((may_alias)) SpeedometerTransmissionRecord {
    attrib::Array ratios;
    unsigned char unk_08[0x78];
    volatile float finalDrive;
};
static_assert(offsetof(SpeedometerTransmissionRecord, ratios) == 0);
static_assert(offsetof(SpeedometerTransmissionRecord, finalDrive) == 0x80);

struct __attribute__((may_alias)) SpeedometerEngineRecord {
    unsigned char unk_00[0x2c];
    attrib::Array limiter;
    unsigned char unk_34[0x24];
    volatile float redline;
    volatile float idle;
};
static_assert(offsetof(SpeedometerEngineRecord, limiter) == 0x2c);
static_assert(offsetof(SpeedometerEngineRecord, redline) == 0x58);
static_assert(offsetof(SpeedometerEngineRecord, idle) == 0x5c);

struct __attribute__((may_alias)) SpeedometerTireRecord {
    unsigned char unk_00[0x28];
    volatile float aspect[2];
    volatile float rim[2];
    unsigned char unk_38[0x08];
    volatile float section[2];
};
static_assert(offsetof(SpeedometerTireRecord, aspect) == 0x28);
static_assert(offsetof(SpeedometerTireRecord, rim) == 0x30);
static_assert(offsetof(SpeedometerTireRecord, section) == 0x40);

unsigned Base(const attrib::CollectionHandle* handle) {
    return reinterpret_cast<const volatile attrib::CollectionHandle*>(handle)->base;
}
float Constant(unsigned address) {
    return *reinterpret_cast<const volatile float*>(address);
}
float ReadFloat(const volatile unsigned& word) {
    return std::bit_cast<float>(static_cast<unsigned>(word));
}
inline void Ordered(long double& value) {
    asm volatile("" : "+t"(value) : : "memory");
}
inline __attribute__((always_inline))
void Publish(volatile unsigned& word, long double value) {
    asm volatile("fstps %0" : "=m"(word) : "t"(value) : "st", "memory");
}
const volatile float* FixedElement(attrib::Array* held, unsigned index) {
    // These record arrays always index header+8; Array::flags is not used.
    const unsigned address = reinterpret_cast<unsigned>(held) + 8u + index * 4u;
    return reinterpret_cast<const volatile float*>(address);
}
}  // namespace

__attribute__((noipa, force_align_arg_pointer))
long double DrivetrainSpeedometer::ReadBorrowed(SpeedometerArguments& incoming) {
    auto* const transmission = reinterpret_cast<attrib::CollectionHandle*>(
        static_cast<unsigned>(incoming.transmissionOrRange));
    auto* const ratios = reinterpret_cast<attrib::Array*>(Base(transmission));
    volatile unsigned speed = 0;
    const unsigned ratioCount = attrib::ArrayGetCount(ratios);
    const unsigned gear = incoming.gear;
    const volatile float* const ratio = gear < ratioCount ?
        FixedElement(ratios, gear) :
        static_cast<const volatile float*>(attrib::DefaultValuePtr(4));

    auto* const transmissionRecord =
        reinterpret_cast<SpeedometerTransmissionRecord*>(Base(transmission));
    long double drive = transmissionRecord->finalDrive;
    Ordered(drive);
    auto* const engine = reinterpret_cast<attrib::CollectionHandle*>(
        static_cast<unsigned>(incoming.engine));
    drive *= *ratio;
    Ordered(drive);

    auto* const initialEngine = reinterpret_cast<SpeedometerEngineRecord*>(Base(engine));
    long double range = initialEngine->redline;
    Ordered(range);
    range -= initialEngine->idle;
    Publish(incoming.transmissionOrRange, range);

    if (drive < Constant(NFS_AT(sharedFloatZero))) {
        drive = -drive;
        Ordered(drive);
    }
    if (drive > Constant(NFS_AT(sharedFloatZero)) &&
        ReadFloat(incoming.transmissionOrRange) > Constant(NFS_AT(sharedFloatZero))) {
        auto* const tires = reinterpret_cast<attrib::CollectionHandle*>(
            static_cast<unsigned>(incoming.tires));
        auto* const tireRecord = reinterpret_cast<SpeedometerTireRecord*>(Base(tires));

        // Native loads rear aspect before reloading the engine base, then
        // completes the rear wheel before reading any front-wheel fields.
        long double rear = tireRecord->aspect[1];
        Ordered(rear);
        auto* const currentEngine =
            reinterpret_cast<SpeedometerEngineRecord*>(Base(engine));
        rear *= Constant(NFS_AT(earlySharedFloat0p01));
        Ordered(rear);
        rear *= tireRecord->section[1];
        Ordered(rear);
        rear *= Constant(NFS_AT(sharedNumeric0p002));
        Ordered(rear);
        long double rearRim = tireRecord->rim[1];
        Ordered(rearRim);
        rearRim *= Constant(NFS_AT(rdata_008A9388));
        Ordered(rearRim);
        rear += rearRim;
        Ordered(rear);
        rear *= Constant(NFS_AT(sharedGeneralHalf));
        Ordered(rear);

        long double front = tireRecord->aspect[0];
        Ordered(front);
        front *= Constant(NFS_AT(earlySharedFloat0p01));
        Ordered(front);
        front *= tireRecord->section[0];
        Ordered(front);
        front *= Constant(NFS_AT(sharedNumeric0p002));
        Ordered(front);
        long double frontRim = tireRecord->rim[0];
        Ordered(frontRim);
        frontRim *= Constant(NFS_AT(rdata_008A9388));
        Ordered(frontRim);
        front += frontRim;
        Ordered(front);
        front *= Constant(NFS_AT(sharedGeneralHalf));
        Ordered(front);
        long double radius = rear + front;
        Ordered(radius);
        radius *= Constant(NFS_AT(sharedGeneralHalf));
        Ordered(radius);

        long double clutch = ReadFloat(incoming.rpm);
        Ordered(clutch);
        clutch -= currentEngine->idle;
        Ordered(clutch);
        clutch /= drive;
        Ordered(clutch);
        clutch /= ReadFloat(incoming.transmissionOrRange);
        Ordered(clutch);
        clutch *= currentEngine->redline;
        Ordered(clutch);
        long double value = radius * clutch;
        Ordered(value);
        // Read the original 3DD67750 bits, not the adjacent decimal literal.
        value *= Constant(NFS_AT(rdata_008A9398));
        Publish(speed, value);
    }

    auto* const limiterRecord = reinterpret_cast<SpeedometerEngineRecord*>(Base(engine));
    attrib::Array* const limiterArray = &limiterRecord->limiter;
    const unsigned limiterCount = attrib::ArrayGetCount(limiterArray);
    const volatile float* const limiter = limiterCount != 0 ?
        FixedElement(limiterArray, 0) :
        static_cast<const volatile float*>(attrib::DefaultValuePtr(4));
    long double limit = *limiter;
    Ordered(limit);
    limit *= Constant(NFS_AT(sharedMetresPerSecondPerMilePerHour));
    Ordered(limit);
    if (!(limit > Constant(NFS_AT(sharedFloatZero)))) return ReadFloat(speed);
    if (static_cast<long double>(ReadFloat(speed)) < limit) return ReadFloat(speed);
    return limit;
}

// The caller's first word is both a held input pointer and a visible F32 home.
__attribute__((naked, noipa))
long double DrivetrainSpeedometer::Read(
        attrib::CollectionHandle*, attrib::CollectionHandle*,
        attrib::CollectionHandle*, unsigned, unsigned, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "add $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
                 "ret" : : "i"(&DrivetrainSpeedometer::ReadBorrowed) : "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x0066c610, nfs::car::DrivetrainSpeedometer::Read);
NFS_DIAGNOSTIC_CODE(0x0066c610, nfs::car::DrivetrainSpeedometer::Read);
