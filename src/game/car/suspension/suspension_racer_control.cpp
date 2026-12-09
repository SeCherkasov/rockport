#if defined(__i386__)
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/car/suspension/suspensionracer.h"
#include "game/car/suspension/chassis_state.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sweep47 {
void NFS_THISCALL Chassis_ComputeAckerman(void*, float, const void*, float*, float*);
}
namespace nfs::math { void TransformVector_401670(const void*, const void*, void*); }

namespace nfs::car {
struct __attribute__((may_alias)) RacerSteeringArguments {
    union { ChassisState* volatile state; volatile unsigned word; volatile float value; };
    volatile unsigned* volatile second;
    volatile unsigned* volatile first;
};
static_assert(sizeof(RacerSteeringArguments) == 12);
namespace {
using Word = unsigned __attribute__((may_alias));
using InputFn = unsigned char NFS_THISCALL(void*);
using SpanFn = long double NFS_THISCALL(void*);
using PublishFn = void NFS_THISCALL(void*, const void*);
struct InputTable { unsigned char unk_00[8]; InputFn* enabled; };
struct SpanTable { unsigned char unk_00[0x1c]; SpanFn* span; };
struct PublishTable { unsigned char unk_00[0x64]; PublishFn* publish; };
struct __attribute__((may_alias)) SteeringAttributes {
    unsigned char unk_00[0x48];
    volatile float range;
};
union __attribute__((may_alias)) AckermanPair { float value[4]; volatile unsigned words[4]; };
template<class T> T& TableOf(void* object) { return **reinterpret_cast<T* volatile*>(object); }
float Constant(unsigned address) { return *reinterpret_cast<const volatile float*>(address); }
unsigned Count(void* array) {
    return ::nfs::attrib::ArrayGetCount(
        reinterpret_cast<const ::nfs::attrib::Array*>(array));
}
const float* Default() { return static_cast<const float*>(::nfs::attrib::DefaultValuePtr(4u)); }
volatile unsigned& ArrayWord(void* array, unsigned index) {
    const unsigned address = reinterpret_cast<unsigned>(array) + 8u + index * 4u;
    return *reinterpret_cast<volatile Word*>(address);
}
long double Positive(unsigned bits) {
    long double value = __builtin_bit_cast(float, bits);
    if (value < Constant(NFS_AT_INT(sharedFloatZero))) value = -value;
    // Keep FCHS before FMUL: directed rounding makes the order observable.
    asm volatile("" : "+t"(value) :: "memory");
    return value;
}
}  // namespace

void SuspensionRacer::Steer(RacerSteeringArguments& actual) {
    void* const input = unkInterface_f4;
    const bool human = input != nullptr && TableOf<InputTable>(input).enabled(input) != 0;
    ChassisState* state = actual.state;
    asm volatile("" : "+r"(state) :: "memory");
    long double amount;
    if (human) {
        amount = HumanSteeringEntry(this, state);
    } else {
        steeringRange.bits = 0x42340000u;
        if (state->chassisCode != 1) {
            auto* const attributes = static_cast<SteeringAttributes*>(steeringAttributes);
            steeringRange.value = static_cast<long double>(attributes->range) *
                                  Constant(NFS_AT_INT(rdata_008A0DBC));
        }
        amount = static_cast<long double>(state->steering.value) * steeringRange.value *
                 Constant(NFS_AT_INT(sharedTurnsPerDegree));
    }
    // Native69EA4B replaces the original state-pointer word with the F32 angle.
    actual.value = amount;
    AckermanPair first, second;
    const unsigned angle = actual.word;
    sweep47::Chassis_ComputeAckerman(this, __builtin_bit_cast(float, angle), state,
                                    first.value, second.value);
    // Output homes remain borrowed across Ackerman and across the first stores.
    const unsigned second0 = second.words[0];
    volatile unsigned* const outSecond = actual.second;
    const unsigned second1 = second.words[1];
    outSecond[0] = second0;
    const unsigned second2 = second.words[2];
    outSecond[1] = second1;
    volatile unsigned* const outFirst = actual.first;
    outSecond[2] = second2;
    const unsigned first0 = first.words[0];
    const unsigned first1 = first.words[1];
    outFirst[0] = first0;
    const unsigned first2 = first.words[2];
    outFirst[1] = first1;
    const unsigned first3 = first.words[3];
    outFirst[2] = first2;
    const unsigned second3 = second.words[3];
    steeringSecondWord = second3;
    steeringFirstResult = first3;
    WallSteer(*state);
}

void SuspensionRacer::PublishWallRotation(ChassisState& state, long double amount) {
    ChassisStateVector rotation;
    rotation.value[1] = amount;
    rotation.bits[0] = 0;
    rotation.bits[2] = 0;
    math::TransformVector_401670(&rotation, &state, &rotation);
    long double first = static_cast<long double>(rotation.value[0]) + state.residualMotion.value[0];
    asm volatile("" : "+t"(first) :: "memory");
    void* sink = unkInterface_e8;
    asm volatile("" : "+r"(sink) :: "memory");
    rotation.value[0] = first;
    rotation.value[1] = static_cast<long double>(rotation.value[1]) + state.residualMotion.value[1];
    rotation.value[2] = static_cast<long double>(rotation.value[2]) + state.residualMotion.value[2];
    TableOf<PublishTable>(sink).publish(sink, &rotation);
}

void SuspensionRacer::WallSteer(ChassisState& state) {
    const unsigned left = wallSteerLeft.bits;
    if (__builtin_bit_cast(float, left) != Constant(NFS_AT_INT(sharedFloatZero)) &&
        wallSteerGate > 2u && state.throttle.value > Constant(NFS_AT_INT(sharedFloatZero))) {
        const long double swing = static_cast<long double>(state.steering.value) *
                                  state.throttle.value * Constant(NFS_AT_INT(earlySharedFloatOneEighth));
        if (static_cast<long double>(__builtin_bit_cast(float, left)) * swing <
            Constant(NFS_AT_INT(sharedFloatZero))) return;
        PublishWallRotation(state, Positive(left) * swing);
    }
    long double spin = state.steering.value;
    unsigned right = wallSteerRight.bits;
    asm volatile("" : "+t"(spin), "+r"(right) :: "memory");
    spin *= state.throttle.value;
    volatile float rounded;
    // Native68EE47 publishes F32 but keeps the wide spin for the sign test.
    asm volatile("fsts %0" : "=m"(rounded), "+t"(spin) :: "memory");
    if (spin * __builtin_bit_cast(float, right) > Constant(NFS_AT_INT(sharedFloatZero)) &&
        wallSteerGate > 2u && state.optionalCode == 0u) {
        long double swing = static_cast<long double>(rounded) * Constant(NFS_AT_INT(rdata_008AB244));
        asm volatile("" : "+t"(swing) :: "memory");
        PublishWallRotation(state, Positive(right) * swing);
    }
}

long double SuspensionRacer::LeadingYawLimit() {
    void* const array = steeringAttributes;
    if (Count(array) == 0) return *Default();
    return __builtin_bit_cast(float, ArrayWord(array, 0));
}

long double SuspensionRacer::YawControlLimit(ChassisStateScalar& actual) {
    void* const gate = unkInterface_f0;
    if (gate == nullptr) return LeadingYawLimit();
    const long double span = TableOf<SpanTable>(gate).span(gate);
    if (span <= Constant(NFS_AT_INT(sharedFloatZero))) return Constant(NFS_AT_INT(sharedFloatZero));
    // Native69EC23/2D rereads the physical incoming float after the callback.
    unsigned negative = actual.value < Constant(NFS_AT_INT(sharedFloatZero));
    asm volatile("" : "+r"(negative) :: "memory");
    long double magnitude = actual.value;
    if (negative != 0) magnitude = -magnitude;
    long double ratio = magnitude / span;
    const float one = Constant(NFS_AT_INT(sharedUnitAndBaseInterface));
    // Native compare must precede either publication into the actual word.
    asm volatile("fcoms %[one]\n\tfnstsw %%ax\n\ttest $5,%%ah\n\tjp 1f\n\t"
                 "fstps %[actual]\n\tjmp 2f\n1:\tfstp %%st(0)\n\tmovl $0x3f800000,%[actual]\n2:"
        : [actual] "=m"(actual.bits) : [one] "m"(one), "t"(ratio) : "ax", "cc", "st", "memory");
    void* const table = steeringAttributes;
    const unsigned entries = Count(table);
    if (entries <= 1u) return LeadingYawLimit();
    const unsigned last = entries - 1u;
    const long double scaled = static_cast<long double>(last) * actual.value;
    // Native __ftol supplies its low DWORD, including overflow/NaN paths.
    const unsigned lowerIndex = static_cast<unsigned>(static_cast<long long>(scaled));
    actual.bits = lowerIndex;
    asm volatile("" :: "m"(actual.bits) : "memory");
    volatile float fraction = scaled - static_cast<long double>(lowerIndex);
    unsigned upperIndex = last;
    if (lowerIndex + 1u < last) upperIndex = lowerIndex + 1u;
    void* const below = steeringAttributes;
    const unsigned belowCount = Count(below);
    const unsigned lowerBits = lowerIndex < belowCount ? ArrayWord(below, lowerIndex) :
        *reinterpret_cast<const volatile Word*>(Default());
    void* above = steeringAttributes;
    asm volatile("" : "+r"(above) :: "memory");
    actual.bits = lowerBits;
    asm volatile("" :: "m"(actual.bits) : "memory");
    const unsigned aboveCount = Count(above);
    const unsigned upperBits = upperIndex < aboveCount ? ArrayWord(above, upperIndex) :
        *reinterpret_cast<const volatile Word*>(Default());
    long double delta = static_cast<long double>(__builtin_bit_cast(float, upperBits)) - actual.value;
    asm volatile("" : "+t"(delta) :: "memory");
    long double product = delta * fraction;
    asm volatile("" : "+t"(product) :: "memory");
    return product + actual.value;
}

void SteeringBorrowed(SuspensionRacer* self, RacerSteeringArguments* actual) { self->Steer(*actual); }
long double YawLimitBorrowed(SuspensionRacer* self, ChassisStateScalar* actual) { return self->YawControlLimit(*actual); }
__attribute__((naked, noipa))
void NFS_THISCALL SuspensionRacer::SteerEntry(void*, void*, void*, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %P0\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $12"
                 :: "i"(&SteeringBorrowed) : "memory");
}
__attribute__((naked, noipa))
long double NFS_THISCALL SuspensionRacer::YawControlLimitEntry(void*, float) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %P0\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&YawLimitBorrowed) : "memory");
}
void NFS_THISCALL SuspensionRacer::WallSteerEntry(void* self, void* state) {
    static_cast<SuspensionRacer*>(self)->WallSteer(*static_cast<ChassisState*>(state));
}
}  // namespace nfs::car
NFS_BIND_CODE(0x0068ed50, nfs::car::SuspensionRacer::WallSteerEntry);
NFS_DIAGNOSTIC_CODE(0x0068ed50, nfs::car::SuspensionRacer::WallSteerEntry);
NFS_BIND_CODE(0x0069e9e0, nfs::car::SuspensionRacer::SteerEntry);
NFS_DIAGNOSTIC_CODE(0x0069e9e0, nfs::car::SuspensionRacer::SteerEntry);
NFS_BIND_CODE(0x0069ebf0, nfs::car::SuspensionRacer::YawControlLimitEntry);
NFS_DIAGNOSTIC_CODE(0x0069ebf0, nfs::car::SuspensionRacer::YawControlLimitEntry);

#else
#include "game/car/suspension/racer_steering_arithmetic.h"
#include "game/sim/clock.h"
namespace nfs::math { void TransformVector_401670(const void*,const void*,void*); }
namespace nfs::car {
using namespace racer_detail;
namespace {
using InputTable=RacerSteeringInputTable;
using SpanTable=RacerSteeringSpanTable;
using PublishTable=RacerSteeringSpinTable;
using SteeringAttributes=RacerSteeringAttributes;
union AckermanPair { float value[4]; volatile unsigned words[4]; };
unsigned Count(void* array) { return static_cast<SteeringAttributes*>(array)->yawLimits.size(); }
const volatile float* Default(RacerSteeringContext& self) { return self.defaultYawLimit; }
unsigned ArrayWord(void* array,unsigned index) { return std::bit_cast<unsigned>(static_cast<SteeringAttributes*>(array)->yawLimits[index]); }
math::Calculation Positive(unsigned bits) { math::Calculation value=std::bit_cast<float>(bits); if(value<0) value=-value; return value; }
}  // namespace

void RacerSteeringContext::Steer(RacerSteeringArguments& actual) {
    return math::WithPrecision([&]<class Real>() -> void {
        void* const input = unkInterface_f4;
        const bool human = input != nullptr && TableOf<InputTable>(input).enabled(input) != 0;
        ChassisState* state = actual.state;
        asm volatile("" : "+r"(state) :: "memory");
        Real amount;
        if (human) {
            amount = HumanSteeringEntry(this, state);
        } else {
            steeringRange.bits = 0x42340000u;
            if (state->chassisCode != 1) {
                auto* const attributes = static_cast<SteeringAttributes*>(steeringAttributes);
                steeringRange.value = static_cast<Real>(attributes->range) *
                                      rdata_008A0DBC;
            }
            amount = static_cast<Real>(state->steering.value) * steeringRange.value *
                     sharedTurnsPerDegree;
        }
        // Native69EA4B replaces the original state-pointer word with the F32 angle.
        actual.value = amount;
        AckermanPair first, second;
        const unsigned angle = actual.word;
        ComputeAckerman(*axle, __builtin_bit_cast(float, angle), state,
                                        first.value, second.value);
        // Output homes remain borrowed across Ackerman and across the first stores.
        const unsigned second0 = second.words[0];
        volatile unsigned* const outSecond = actual.second;
        const unsigned second1 = second.words[1];
        outSecond[0] = second0;
        const unsigned second2 = second.words[2];
        outSecond[1] = second1;
        volatile unsigned* const outFirst = actual.first;
        outSecond[2] = second2;
        const unsigned first0 = first.words[0];
        const unsigned first1 = first.words[1];
        outFirst[0] = first0;
        const unsigned first2 = first.words[2];
        outFirst[1] = first1;
        const unsigned first3 = first.words[3];
        outFirst[2] = first2;
        const unsigned second3 = second.words[3];
        steeringSecondWord = second3;
        steeringFirstResult = first3;
        WallSteer(*state);
    });
}

void RacerSteeringContext::PublishWallRotation(ChassisState& state, math::Calculation amount) {
    return math::WithPrecision([&]<class Real>() -> void {
        ChassisStateVector rotation;
        rotation.value[1] = amount;
        rotation.bits[0] = 0;
        rotation.bits[2] = 0;
        math::TransformVector_401670(&rotation, &state, &rotation);
        Real first = static_cast<Real>(rotation.value[0]) + state.residualMotion.value[0];
        Ordered(first);
        void* sink = unkInterface_e8;
        asm volatile("" : "+r"(sink) :: "memory");
        rotation.value[0] = first;
        rotation.value[1] = static_cast<Real>(rotation.value[1]) + state.residualMotion.value[1];
        rotation.value[2] = static_cast<Real>(rotation.value[2]) + state.residualMotion.value[2];
        TableOf<PublishTable>(sink).publish(sink, &rotation);
    });
}

void RacerSteeringContext::WallSteer(ChassisState& state) {
    return math::WithPrecision([&]<class Real>() -> void {
        const unsigned left = wallSteerLeft.bits;
        if (__builtin_bit_cast(float, left) != sharedFloatZero &&
            wallSteerGate > 2u && state.throttle.value > sharedFloatZero) {
            const Real swing = static_cast<Real>(state.steering.value) *
                                      state.throttle.value * earlySharedFloatOneEighth;
            if (static_cast<Real>(__builtin_bit_cast(float, left)) * swing <
                sharedFloatZero) return;
            PublishWallRotation(state, static_cast<Real>(Positive(left)) * swing);
        }
        Real spin = state.steering.value;
        unsigned right = wallSteerRight.bits;
        Ordered(spin); asm volatile("" : "+r"(right) :: "memory");
        spin *= state.throttle.value;
        volatile float rounded;
        // Native68EE47 publishes F32 but keeps the wide spin for the sign test.
        PublishKeep(rounded,spin);
        if (spin * __builtin_bit_cast(float, right) > sharedFloatZero &&
            wallSteerGate > 2u && state.optionalCode == 0u) {
            Real swing = static_cast<Real>(rounded) * rdata_008AB244;
            Ordered(swing);
            PublishWallRotation(state, static_cast<Real>(Positive(right)) * swing);
        }
    });
}

math::Calculation RacerSteeringContext::LeadingYawLimit() {
    return math::WithPrecision([&]<class Real>() -> math::Calculation {
        void* const array = steeringAttributes;
        if (Count(array) == 0) return *Default(*this);
        return __builtin_bit_cast(float, ArrayWord(array, 0));
    });
}

math::Calculation RacerSteeringContext::YawControlLimit(ChassisStateScalar& actual) {
    return math::WithPrecision([&]<class Real>() -> math::Calculation {
        void* const gate = unkInterface_f0;
        if (gate == nullptr) return LeadingYawLimit();
        const Real span = TableOf<SpanTable>(gate).span(gate);
        if (span <= sharedFloatZero) return sharedFloatZero;
        // Native69EC23/2D rereads the physical incoming float after the callback.
        unsigned negative = actual.value < sharedFloatZero;
        asm volatile("" : "+r"(negative) :: "memory");
        Real magnitude = actual.value;
        if (negative != 0) magnitude = -magnitude;
        Real ratio = magnitude / span;
        const float one = sharedUnitAndBaseInterface;
        // Native compare must precede either publication into the actual word.
        actual.value = ratio < one ? ratio : one;
        void* const table = steeringAttributes;
        const unsigned entries = Count(table);
        if (entries <= 1u) return LeadingYawLimit();
        const unsigned last = entries - 1u;
        const Real scaled = static_cast<Real>(last) * actual.value;
        // Native __ftol supplies its low DWORD, including overflow/NaN paths.
        const unsigned lowerIndex = static_cast<unsigned>(math::IntegerConversion::ToInt64(scaled));
        actual.bits = lowerIndex;
        asm volatile("" :: "m"(actual.bits) : "memory");
        volatile float fraction = scaled - static_cast<Real>(lowerIndex);
        unsigned upperIndex = last;
        if (lowerIndex + 1u < last) upperIndex = lowerIndex + 1u;
        void* const below = steeringAttributes;
        const unsigned belowCount = Count(below);
        const unsigned lowerBits = lowerIndex < belowCount ? ArrayWord(below, lowerIndex) :
            *reinterpret_cast<const volatile Word*>(Default(*this));
        void* above = steeringAttributes;
        asm volatile("" : "+r"(above) :: "memory");
        actual.bits = lowerBits;
        asm volatile("" :: "m"(actual.bits) : "memory");
        const unsigned aboveCount = Count(above);
        const unsigned upperBits = upperIndex < aboveCount ? ArrayWord(above, upperIndex) :
            *reinterpret_cast<const volatile Word*>(Default(*this));
        Real delta = static_cast<Real>(__builtin_bit_cast(float, upperBits)) - actual.value;
        Ordered(delta);
        Real product = delta * fraction;
        Ordered(product);
        return product + actual.value;
    });
}


} // namespace nfs::car
#endif
