#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/mid_rdata_numeric_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/car/suspension/suspensionsimple.h"
#include "game/car/suspension/chassis_state.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sweep47 {
void NFS_THISCALL Chassis_ComputeAckerman(void*, float, const void*, float*, float*);
}
namespace nfs::car { void NFS_THISCALL Emit_6903c0(void*, void*); }
namespace nfs::math {
long double LengthOf_410180(const float*);
float Dot3(const float*, const float*);
void Subtract3(const float*, const float*, float*);
}
namespace nfs::car {
union __attribute__((may_alias)) SimpleControlWord {
    volatile unsigned bits;
    volatile float value;
    void* volatile pointer;
};
struct __attribute__((may_alias)) SimpleSteeringArguments {
    SimpleControlWord first;
    volatile unsigned* volatile outFirst;
    volatile unsigned* volatile outSecond;
};
static_assert(sizeof(SimpleControlWord) == 4);
static_assert(sizeof(SimpleSteeringArguments) == 12);
namespace {
struct __attribute__((may_alias)) SteeringAttributes {
    unsigned char unk_00[0x48];
    volatile float gain;
};
struct __attribute__((may_alias)) TransmissionSplit {
    unsigned char unk_00[0x70];
    volatile unsigned fraction;
};
struct __attribute__((may_alias)) DriveWheel {
    unsigned char unk_00[0x78];
    ChassisStateScalar support;
    unsigned char unk_7c[0x64];
    ChassisStateScalar torque;
    ChassisStateScalar traction;
    unsigned char unk_e8[0x24];
    volatile unsigned char torqueLocked;
    volatile unsigned char marked;
};
struct __attribute__((may_alias)) CollisionRecord {
    float point[3];
    unsigned unk_0c;
    union { float normal[3]; struct { float unk_10; ChassisStateScalar lateral; float unk_18; }; };
    volatile unsigned kind;
    float velocity[3];
};
union __attribute__((may_alias)) SteeringResult { float value[4]; volatile unsigned bits[4]; };
using ReadFn = long double NFS_THISCALL(void*);
using VectorFn = const float* NFS_THISCALL(void*);
using ExtentFn = const float* NFS_THISCALL(void*, float*);
struct ReadTable { unsigned char unk_00[0x20]; ReadFn* read; };
struct PositionTable { unsigned char unk_00[0x20]; VectorFn* position; };
struct ExtentTable { unsigned char unk_00[0x48]; ExtentFn* extent; };
struct AxesTable { unsigned char unk_00[0x98]; VectorFn* up; VectorFn* forward; };
static_assert(offsetof(DriveWheel, torque) == 0xe0);
static_assert(offsetof(DriveWheel, traction) == 0xe4);
static_assert(offsetof(DriveWheel, torqueLocked) == 0x10c);
static_assert(offsetof(DriveWheel, marked) == 0x10d);
static_assert(offsetof(CollisionRecord, lateral) == 0x14);
static_assert(offsetof(CollisionRecord, kind) == 0x1c);
static_assert(offsetof(CollisionRecord, velocity) == 0x20);
template<class T> T& TableOf(void* object) { return **reinterpret_cast<T* volatile*>(object); }
float Constant(unsigned address) { return *reinterpret_cast<const volatile float*>(address); }
float Value(const float* address) { return *reinterpret_cast<const volatile float*>(address); }
long double DotWide(const float* a, const float* b) {
    long double result;
    asm volatile("" : "=t"(result) : "0"(math::Dot3(a, b)) : "memory");
    return result;
}
}  // namespace

void SuspensionSimple::Steer(SimpleSteeringArguments& actual) {
    auto* const state = static_cast<ChassisState*>(actual.first.pointer);
    long double peak = state->brake.value;
    asm volatile("" : "+t"(peak) :: "memory");
    long double high = state->stopInput.value;
    // Native69FB31 writes high into the original state-pointer word before comparing.
    asm volatile("fsts %0" : "=m"(actual.first.value), "+t"(high) :: "memory");
    if (high > peak) peak = actual.first.value;
    actual.first.value = static_cast<long double>(Constant(NFS_AT_INT(sharedUnitAndBaseInterface))) -
                         state->throttle.value;
    if (!(peak > actual.first.value)) peak = actual.first.value;
    long double angle = peak * Constant(NFS_AT_INT(earlySharedFloatFifteen)) +
                        Constant(NFS_AT_INT(rdata_008A0DBC));
    // Native69FB6E publishes degrees but multiplies the retained wide value.
    asm volatile("fsts %0" : "=m"(steeringDegrees.value), "+t"(angle) :: "memory");
    unsigned mode = state->chassisCode;
    asm volatile("" : "+r"(mode), "+t"(angle) :: "memory");
    angle *= state->steering.value;
    if (mode != 1u) {
        auto* const attributes = static_cast<SteeringAttributes*>(steeringAttributes);
        angle *= attributes->gain;
    }
    angle *= Constant(NFS_AT_INT(sharedTurnsPerDegree));
    ChassisStateScalar turns;
    turns.value = angle;
    const unsigned turnsBits = turns.bits;
    SteeringResult outer, inner;
    sweep47::Chassis_ComputeAckerman(this, __builtin_bit_cast(float, turnsBits), state,
                                    outer.value, inner.value);
    const unsigned inner0 = inner.bits[0];
    volatile unsigned* const outFirst = actual.outFirst;
    const unsigned inner1 = inner.bits[1];
    outFirst[0] = inner0;
    const unsigned inner2 = inner.bits[2];
    outFirst[1] = inner1;
    volatile unsigned* const outSecond = actual.outSecond;
    outFirst[2] = inner2;
    const unsigned outer0 = outer.bits[0];
    const unsigned outer1 = outer.bits[1];
    outSecond[0] = outer0;
    const unsigned outer2 = outer.bits[2];
    outSecond[1] = outer1;
    const unsigned outer3 = outer.bits[3];
    outSecond[2] = outer2;
    const unsigned inner3 = inner.bits[3];
    steeringOuterWord = outer3;
    steeringInnerWord = inner3;
    Emit_6903c0(this, state);
}

void SuspensionSimple::PushDriveWheel(unsigned index, const volatile float& share,
                                      long double scale, unsigned char mark, bool last) {
    auto& wheel = *static_cast<DriveWheel*>(wheels[index]);
    if (!(wheel.support.value > Constant(NFS_AT_INT(sharedFloatZero)))) return;
    if (wheel.torqueLocked == 0) {
        long double impulse = static_cast<long double>(share) * Constant(NFS_AT_INT(sharedGeneralHalf));
        asm volatile("" : "+t"(impulse) :: "memory");
        wheel.torque.value = impulse + wheel.torque.value;
    }
    if (last) {
        // Native69FDF4 multiplies before the last wheel's BYTE publication.
        long double next = scale * wheel.traction.value;
        asm volatile("" : "+t"(next) :: "memory");
        wheel.marked = mark;
        wheel.traction.value = next;
    } else {
        wheel.marked = mark;
        wheel.traction.value = scale * wheel.traction.value;
    }
}

void SuspensionSimple::DistributeDrive(SimpleControlWord& actual) {
    void* const input = unkInterface_f4;
    if (input == nullptr) return;
    long double reading = TableOf<ReadTable>(input).read(input);
    ChassisStateScalar sample;
    asm volatile("fsts %0" : "=m"(sample.value), "+t"(reading) :: "memory");
    unsigned negative = reading < Constant(NFS_AT_INT(sharedFloatZero));
    asm volatile("" : "+r"(negative) :: "memory");
    long double magnitude = sample.value;
    if (negative) magnitude = -magnitude;
    if (magnitude <= Constant(NFS_AT_INT(sharedVehicleAndMathEpsilon))) return;
    auto* const split = static_cast<TransmissionSplit*>(driveAttributes);
    ChassisStateScalar fraction;
    fraction.bits = split->fraction;
    long double front = fraction.value;
    auto* state = static_cast<ChassisState*>(actual.pointer);
    asm volatile("" : "+t"(front), "+r"(state) :: "memory");
    front *= sample.value;
    unsigned control = *reinterpret_cast<const volatile unsigned char*>(&state->controlFlags) & 1u;
    asm volatile("" : "+t"(front), "+r"(control) :: "memory");
    ChassisStateScalar nearShare;
    nearShare.value = front;
    unsigned char mark = control != 0;
    if (!mark && static_cast<short>(state->optionalCode) <= 3 &&
        state->throttle.value > Constant(NFS_AT_INT(sharedGeneralHalf))) mark = 1;
    long double scale = state->optionalScale.value;
    asm volatile("" : "+t"(scale) :: "memory");
    scale *= state->optionalAmount.value;
    if (control) scale *= Constant(NFS_AT_INT(sharedFloatQuarter));
    if (nearShare.value != Constant(NFS_AT_INT(sharedFloatZero))) {
        PushDriveWheel(0, nearShare.value, scale, mark, false);
        PushDriveWheel(1, nearShare.value, scale, mark, false);
    }
    // Native69FD59 overwrites the original body-pointer word with the rear share.
    actual.value = (static_cast<long double>(Constant(NFS_AT_INT(sharedUnitAndBaseInterface))) -
                    fraction.value) * sample.value;
    if (actual.value != Constant(NFS_AT_INT(sharedFloatZero))) {
        PushDriveWheel(2, actual.value, scale, mark, false);
        PushDriveWheel(3, actual.value, scale, mark, true);
    }
}

void SuspensionSimple::OnCollision(SimpleControlWord& actual) {
    auto* const record = static_cast<CollisionRecord*>(actual.pointer);
    if ((record->kind & 7u) != 2u) return;
    long double lateral = record->lateral.value;
    if (lateral < Constant(NFS_AT_INT(sharedFloatZero))) lateral = -lateral;
    if (!(lateral < Constant(NFS_AT_INT(earlySharedFloat0p1))) ||
        !(collisionResponse.value == Constant(NFS_AT_INT(sharedFloatZero)))) return;
    if (unkInterface_ec == nullptr ||
        !(math::LengthOf_410180(record->velocity) < Constant(NFS_AT_INT(rdata_008AAD28)))) return;
    void* body = unkInterface_ec;
    const float* const up = TableOf<AxesTable>(body).up(body);
    body = unkInterface_ec;
    const float* const forward = TableOf<AxesTable>(body).forward(body);
    const float* const normal = record->normal;
    if (!(DotWide(normal, up) <= Constant(NFS_AT_INT(sharedFloatZero)))) return;
    void* const positionFrame = unkInterface_e8;
    float offset[3];
    math::Subtract3(record->point, TableOf<PositionTable>(positionFrame).position(positionFrame), offset);
    long double projected = static_cast<long double>(Value(offset + 2)) * Value(up + 2);
    asm volatile("" : "+t"(projected) :: "memory");
    void* extentFrame = unkInterface_e8;
    auto* extentTable = &TableOf<ExtentTable>(extentFrame);
    asm volatile("" : "+t"(projected), "+r"(extentFrame), "+r"(extentTable) :: "memory");
    projected += static_cast<long double>(Value(offset + 1)) * Value(up + 1);
    projected += static_cast<long double>(Value(offset)) * Value(up);
    // Native69FAB1 publishes the projection into the original record-pointer word.
    actual.value = projected;
    const float* const extent = extentTable->extent(extentFrame, offset);
    if (!(static_cast<long double>(Value(extent + 2)) * Constant(NFS_AT_INT(sharedFloatThreeQuarters)) <
          actual.value)) return;
    const long double dot = DotWide(normal, forward);
    const float origin = dot > Constant(NFS_AT_INT(sharedFloatZero)) ?
        Constant(NFS_AT_INT(sharedUnitAndBaseInterface)) : Constant(NFS_AT_INT(sharedVehicleAndMathNegativeOne));
    collisionResponse.value = static_cast<long double>(origin) - dot;
}

void SimpleSteerBorrowed(SuspensionSimple* self, SimpleSteeringArguments* actual) { self->Steer(*actual); }
void SimpleDriveBorrowed(SuspensionSimple* self, SimpleControlWord* actual) { self->DistributeDrive(*actual); }
void SimpleCollisionBorrowed(void* listener, SimpleControlWord* actual) {
    const unsigned owner = reinterpret_cast<unsigned>(listener) - 0x90u;
    reinterpret_cast<SuspensionSimple*>(owner)->OnCollision(*actual);
}
__attribute__((naked, noipa))
void NFS_THISCALL SuspensionSimple::SteerEntry(void*, void*, void*, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %P0\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $12"
                 :: "i"(&SimpleSteerBorrowed) : "memory");
}
__attribute__((naked, noipa))
void NFS_THISCALL SuspensionSimple::DistributeDriveEntry(void*, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %P0\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&SimpleDriveBorrowed) : "memory");
}
__attribute__((naked, noipa))
void NFS_THISCALL SuspensionSimple::OnCollisionEntry(void*, const void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %P0\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&SimpleCollisionBorrowed) : "memory");
}
}  // namespace nfs::car
NFS_BIND_CODE(0x0069fb20, nfs::car::SuspensionSimple::SteerEntry);
NFS_DIAGNOSTIC_CODE(0x0069fb20, nfs::car::SuspensionSimple::SteerEntry);
NFS_BIND_CODE(0x0069fc00, nfs::car::SuspensionSimple::DistributeDriveEntry);
NFS_DIAGNOSTIC_CODE(0x0069fc00, nfs::car::SuspensionSimple::DistributeDriveEntry);
NFS_BIND_CODE(0x0069f9c0, nfs::car::SuspensionSimple::OnCollisionEntry);
NFS_DIAGNOSTIC_CODE(0x0069f9c0, nfs::car::SuspensionSimple::OnCollisionEntry);
