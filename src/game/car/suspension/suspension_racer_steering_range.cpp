#if defined(__i386__)
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/car/suspension/suspensionracer.h"
#include "game/car/suspension/chassis_state.h"
#include "game/car/suspension/chassis_response_graphs.h"
#include "core/hook.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
long double NFS_THISCALL TableGetValue_6533b0(const void*, float);
long double NFS_THISCALL InterpolateKeyedTable(const void*, float);
}

namespace nfs::car {
// Native68E9E0 borrows both incoming words as F32 scratch after retaining state.
struct __attribute__((may_alias)) RacerSteeringRangeArguments {
    union { ChassisState* volatile state; volatile float range; };
    union { volatile int driverKind; volatile float scratch; volatile unsigned scratchBits; };
};
static_assert(sizeof(RacerSteeringRangeArguments) == 8);
static_assert(offsetof(RacerSteeringRangeArguments, scratch) == 4);

struct RacerSteeringRangeFrame {
    ChassisState* state;
    unsigned demandBits;
    long double answer;
};

namespace {
using TuningsFn = const void* NFS_THISCALL(void*);
struct VehicleSteeringTable {
    unsigned char unk_00[0xcc];
    TuningsFn* tunings;
};
struct __attribute__((may_alias)) SteeringTunings { volatile float rangeScale; };
struct __attribute__((may_alias)) SteeringWheel {
    unsigned char unk_00[0x118];
    volatile float slip;
};
struct __attribute__((may_alias)) SteeringRangeStorage {
    unsigned char unk_00[0x48];
    void* volatile vehicle;
    unsigned char unk_4c[0xe0];
    volatile float rememberedRange;
    unsigned char unk_130[0x10];
    volatile float smoothedDemand;
    unsigned char unk_144[0x60];
    volatile float collisionTimer;
    unsigned char unk_1a8[0x14];
    SteeringWheel* volatile leftRear;
    SteeringWheel* volatile rightRear;
};
static_assert(offsetof(VehicleSteeringTable, tunings) == 0xcc);
static_assert(offsetof(SteeringWheel, slip) == 0x118);
static_assert(offsetof(SteeringRangeStorage, vehicle) == 0x48);
static_assert(offsetof(SteeringRangeStorage, rememberedRange) == 0x12c);
static_assert(offsetof(SteeringRangeStorage, smoothedDemand) == 0x140);
static_assert(offsetof(SteeringRangeStorage, collisionTimer) == 0x1a4);
static_assert(offsetof(SteeringRangeStorage, leftRear) == 0x1bc);
static_assert(offsetof(SteeringRangeStorage, rightRear) == 0x1c0);

SteeringRangeStorage& Storage(SuspensionRacer& self) {
    return reinterpret_cast<SteeringRangeStorage&>(self);
}
const volatile float& Constant(unsigned address) {
    return *reinterpret_cast<const volatile float*>(address);
}
float Value(unsigned word) { return __builtin_bit_cast(float, word); }

unsigned AbsoluteKey(const volatile float& value) {
    union __attribute__((may_alias)) {
        volatile float value;
        volatile unsigned bits;
    } key;
    asm volatile("flds %1\n\tfabs\n\tfstps %0"
                 : "=m"(key.value) : "m"(value) : "st", "memory");
    // Borrow the rounded key word without another x87 load/store transport.
    return key.bits;
}
long double AbsoluteWide(const volatile float& value) {
    long double answer;
    asm volatile("flds %1\n\tfabs" : "=t"(answer) : "m"(value));
    return answer;
}

// Accepted thiscall1 samplers consume the raw key word and return wide ST0.
__attribute__((naked, noipa)) long double NFS_THISCALL
SampleRangeRaw(const void*, unsigned) {
    asm volatile("jmp %P0" : : "i"(&math::TableGetValue_6533b0) : "memory");
}
__attribute__((naked, noipa)) long double NFS_THISCALL
SampleCollisionRaw(const void*, unsigned) {
    asm volatile("jmp %P0" : : "i"(&math::InterpolateKeyedTable) : "memory");
}
long double RangeTable(unsigned table, unsigned key) {
    return SampleRangeRaw(reinterpret_cast<const void*>(table), key);
}
}  // namespace

bool SuspensionRacer::PrepareSteeringRange(RacerSteeringRangeFrame& frame,
                                          RacerSteeringRangeArguments& actual) {
    frame.state = actual.state;
    // State is held independently of the overwritten incoming pointer home.
    asm volatile("" : "+r"(frame.state) : : "memory");
    frame.demandBits = frame.state->steering.bits;
    actual.range = RangeTable(NFS_AT_INT(data_008F8F30),
                              frame.state->dampingAxisX.bits[2]);
    // The native driver-kind read occurs after the unconditional table callback.
    const int kind = actual.driverKind;
    if (kind == 1) {
        actual.range = RangeTable(NFS_AT_INT(data_008F8F44),
                                  frame.state->dampingAxisX.bits[2]);
    } else if (kind == 2) {
        frame.answer = Constant(NFS_AT_INT(rdata_008A0DBC));
        return false;
    }
    return true;
}

void SuspensionRacer::BoostSteeringRange(RacerSteeringRangeFrame& frame,
                                        RacerSteeringRangeArguments& actual) {
    const long double throttle = frame.state->throttle.value;
    const unsigned speedKey = frame.state->dampingAxisX.bits[2];
    // Native68EA5D overwrites the original driver-kind home before sampling.
    actual.scratch = Constant(NFS_AT_INT(sharedUnitAndBaseInterface)) -
        ((throttle + Constant(NFS_AT_INT(sharedUnitAndBaseInterface))) -
         (static_cast<long double>(frame.state->stopInput.value) +
          frame.state->brake.value) * Constant(NFS_AT_INT(sharedGeneralHalf))) *
        Constant(NFS_AT_INT(sharedGeneralHalf));
    const long double boost = RangeTable(NFS_AT_INT(data_008F8F6C), speedKey);
    actual.range = (boost *
                     Constant(NFS_AT_INT(data_008F8AB4)) * actual.scratch +
                     Constant(NFS_AT_INT(sharedUnitAndBaseInterface))) * actual.range;
    const unsigned demandKey = AbsoluteKey(Storage(*this).smoothedDemand);
    const long double byDemand = RangeTable(NFS_AT_INT(data_008F8F58), demandKey);
    actual.range = byDemand * actual.range;
}

void SuspensionRacer::TuneSteeringRange(RacerSteeringRangeFrame& frame,
                                       RacerSteeringRangeArguments& actual) {
    SteeringRangeStorage& own = Storage(*this);
    void* const vehicle = own.vehicle;
    auto& table = **reinterpret_cast<VehicleSteeringTable* volatile*>(vehicle);
    const auto* const tunings = static_cast<const SteeringTunings*>(table.tunings(vehicle));
    if (tunings != nullptr) {
        frame.answer = (static_cast<long double>(tunings->rangeScale) *
                         Constant(NFS_AT_INT(sharedFloat0p2)) +
                         Constant(NFS_AT_INT(sharedUnitAndBaseInterface))) * actual.range;
        // Native68EABD publishes F32 while retaining the wide tuned answer.
        actual.range = frame.answer;
    } else {
        frame.answer = actual.range;
    }
    if (!(own.collisionTimer > Constant(NFS_AT_INT(sharedFloatZero)))) return;
    const long double age = Constant(NFS_AT_INT(sharedUnitAndBaseInterface)) - own.collisionTimer;
    actual.scratch = age;
    if (age < Constant(NFS_AT_INT(sharedUnitAndBaseInterface)) &&
        actual.scratch > Constant(NFS_AT_INT(sharedFloatZero))) {
        const long double speed = static_cast<long double>(frame.state->dampingAxisX.value[2]) *
                                  Constant(NFS_AT_INT(rdata_008AB240));
        volatile float share = Constant(NFS_AT_INT(sharedUnitAndBaseInterface)) < speed ?
                               1.0L : speed;
        const unsigned ageKey = actual.scratchBits;
        const long double fade = SampleCollisionRaw(
            ChassisResponseGraphs::CollisionSteeringFade(), ageKey);
        frame.answer = (fade + (Constant(NFS_AT_INT(sharedUnitAndBaseInterface)) - share) *
                          (Constant(NFS_AT_INT(sharedUnitAndBaseInterface)) - fade)) * actual.range;
    }
}

long double SuspensionRacer::PublishSteeringRange(RacerSteeringRangeFrame& frame,
                                                 RacerSteeringRangeArguments& actual) {
    SteeringRangeStorage& own = Storage(*this);
    SteeringWheel* left = own.leftRear;
    SteeringWheel* right = own.rightRear;
    asm volatile("" : "+r"(left), "+r"(right) : : "memory");
    actual.scratch = static_cast<long double>(left->slip) *
                     Constant(NFS_AT_INT(sharedDegreesPerTurn));
    actual.range = static_cast<long double>(right->slip) *
                   Constant(NFS_AT_INT(sharedDegreesPerTurn));
    bool clampToSlip = false;
    if (Value(frame.demandBits) > Constant(NFS_AT_INT(sharedFloatZero)) &&
        actual.range > Constant(NFS_AT_INT(sharedFloatZero))) {
        clampToSlip = true;
    } else if (Value(frame.demandBits) < Constant(NFS_AT_INT(sharedFloatZero)) &&
               actual.scratch < Constant(NFS_AT_INT(sharedFloatZero))) {
        actual.range = -static_cast<long double>(actual.scratch);
        clampToSlip = true;
    } else if (AbsoluteWide(own.smoothedDemand) >= Constant(NFS_AT_INT(sharedGeneralHalf))) {
        actual.range = own.rememberedRange -
                       static_cast<long double>(frame.state->step.value) *
                       Constant(NFS_AT_INT(sharedFloatZero));
        if (!(frame.answer > actual.range)) frame.answer = actual.range;
    }
    if (clampToSlip) {
        if (!(frame.answer > actual.range)) frame.answer = actual.range;
        if (!(frame.answer < Constant(NFS_AT_INT(rdata_008A0DBC)))) {
            frame.answer = Constant(NFS_AT_INT(rdata_008A0DBC));
        }
    }
    if (!(frame.answer < Constant(NFS_AT_INT(rdata_008A0DBC)))) {
        frame.answer = Constant(NFS_AT_INT(rdata_008A0DBC));
    }
    // The remembered F32 value must not replace the wide ST0 result.
    own.rememberedRange = frame.answer;
    return frame.answer;
}

long double SuspensionRacer::CalculateMaximumSteering(RacerSteeringRangeArguments& actual) {
    RacerSteeringRangeFrame frame;
    if (!PrepareSteeringRange(frame, actual)) return frame.answer;
    BoostSteeringRange(frame, actual);
    TuneSteeringRange(frame, actual);
    return PublishSteeringRange(frame, actual);
}

namespace {
__attribute__((force_align_arg_pointer)) long double
SteeringRangeBorrowed(SuspensionRacer* self, RacerSteeringRangeArguments* actual) {
    return self->CalculateMaximumSteering(*actual);
}
}  // namespace

__attribute__((naked, noipa)) long double NFS_THISCALL
SuspensionRacer::MaximumSteeringEntry(void*, const void*, int) {
    asm volatile("leal 4(%%esp), %%eax\n\t"
                 "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\taddl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
                 : : "i"(&SteeringRangeBorrowed) : "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x0068e9e0, nfs::car::SuspensionRacer::MaximumSteeringEntry);
NFS_DIAGNOSTIC_CODE(0x0068e9e0, nfs::car::SuspensionRacer::MaximumSteeringEntry);

#else
#include "game/car/suspension/racer_steering_arithmetic.h"
#include "game/sim/clock.h"
namespace nfs::math { void TransformVector_401670(const void*,const void*,void*); }
namespace nfs::car {
using namespace racer_detail;
// Native68E9E0 borrows both incoming words as F32 scratch after retaining state.
namespace {
using VehicleSteeringTable=RacerSteeringVehicleTable;
struct SteeringTunings { volatile float rangeScale; };
struct SteeringWheel { unsigned char unk_00[0x118]; volatile float slip; };
using SteeringRangeStorage=RacerSteeringContext;
SteeringRangeStorage& Storage(RacerSteeringContext& self) { return self; }
float Value(unsigned word) { return std::bit_cast<float>(word); }
}  // namespace

bool RacerSteeringContext::PrepareSteeringRange(RacerSteeringRangeFrame& frame,
                                          RacerSteeringRangeArguments& actual) {
    return math::WithPrecision([&]<class Real>() -> bool {
        frame.state = actual.state;
        // State is held independently of the overwritten incoming pointer home.
        asm volatile("" : "+r"(frame.state) : : "memory");
        frame.demandBits = frame.state->steering.bits;
        actual.range = SampleGraph(*this,RacerSteeringGraph::Range,
                                  frame.state->dampingAxisX.bits[2]);
        // The native driver-kind read occurs after the unconditional table callback.
        const int kind = actual.driverKind;
        if (kind == 1) {
            actual.range = SampleGraph(*this,RacerSteeringGraph::AlternateRange,
                                      frame.state->dampingAxisX.bits[2]);
        } else if (kind == 2) {
            frame.answer = rdata_008A0DBC;
            return false;
        }
        return true;
    });
}

void RacerSteeringContext::BoostSteeringRange(RacerSteeringRangeFrame& frame,
                                        RacerSteeringRangeArguments& actual) {
    return math::WithPrecision([&]<class Real>() -> void {
        const Real throttle = frame.state->throttle.value;
        const unsigned speedKey = frame.state->dampingAxisX.bits[2];
        // Native68EA5D overwrites the original driver-kind home before sampling.
        actual.scratch = sharedUnitAndBaseInterface -
            ((throttle + sharedUnitAndBaseInterface) -
             (static_cast<Real>(frame.state->stopInput.value) +
              frame.state->brake.value) * sharedGeneralHalf) *
            sharedGeneralHalf;
        const Real boost = SampleGraph(*this,RacerSteeringGraph::Speed, speedKey);
        actual.range = (boost *
                         globals->rangeBoost * actual.scratch +
                         sharedUnitAndBaseInterface) * actual.range;
        const unsigned demandKey = AbsoluteKey(Storage(*this).smoothedDemand);
        const Real byDemand = SampleGraph(*this,RacerSteeringGraph::Demand, demandKey);
        actual.range = byDemand * actual.range;
    });
}

void RacerSteeringContext::TuneSteeringRange(RacerSteeringRangeFrame& frame,
                                       RacerSteeringRangeArguments& actual) {
    return math::WithPrecision([&]<class Real>() -> void {
        SteeringRangeStorage& own = Storage(*this);
        void* const vehicle = own.wheelTuningSource;
        auto& table = **reinterpret_cast<VehicleSteeringTable* volatile*>(vehicle);
        const auto* const tunings = reinterpret_cast<const SteeringTunings*>(table.tunings(vehicle));
        if (tunings != nullptr) {
            frame.answer = (static_cast<Real>(tunings->rangeScale) *
                             sharedFloat0p2 +
                             sharedUnitAndBaseInterface) * actual.range;
            // Native68EABD publishes F32 while retaining the wide tuned answer.
            actual.range = frame.answer;
        } else {
            frame.answer = actual.range;
        }
        if (!(own.collisionTimer > sharedFloatZero)) return;
        const Real age = Real(sharedUnitAndBaseInterface) - own.collisionTimer;
        actual.scratch = age;
        if (age < sharedUnitAndBaseInterface &&
            actual.scratch > sharedFloatZero) {
            const Real speed = static_cast<Real>(frame.state->dampingAxisX.value[2]) *
                                      rdata_008AB240;
            volatile float share = sharedUnitAndBaseInterface < speed ?
                                   Real(1) : speed;
            const unsigned ageKey = actual.scratchBits;
            const Real fade = math::InterpolateKeyedTable(collisionGraph, std::bit_cast<float>(ageKey));
            frame.answer = (fade + (Real(sharedUnitAndBaseInterface) - share) *
                              (sharedUnitAndBaseInterface - fade)) * actual.range;
        }
    });
}

math::Calculation RacerSteeringContext::PublishSteeringRange(RacerSteeringRangeFrame& frame,
                                                 RacerSteeringRangeArguments& actual) {
    return math::WithPrecision([&]<class Real>() -> math::Calculation {
        SteeringRangeStorage& own = Storage(*this);
        auto* left = static_cast<SteeringWheel*>(own.wheels[2]);
        auto* right = static_cast<SteeringWheel*>(own.wheels[3]);
        asm volatile("" : "+r"(left), "+r"(right) : : "memory");
        actual.scratch = static_cast<Real>(left->slip) *
                         sharedDegreesPerTurn;
        actual.range = static_cast<Real>(right->slip) *
                       sharedDegreesPerTurn;
        bool clampToSlip = false;
        if (Value(frame.demandBits) > sharedFloatZero &&
            actual.range > sharedFloatZero) {
            clampToSlip = true;
        } else if (Value(frame.demandBits) < sharedFloatZero &&
                   actual.scratch < sharedFloatZero) {
            actual.range = -static_cast<Real>(actual.scratch);
            clampToSlip = true;
        } else if (AbsoluteWide(own.smoothedDemand) >= sharedGeneralHalf) {
            actual.range = own.rememberedRange -
                           static_cast<Real>(frame.state->step.value) *
                           sharedFloatZero;
            if (!(frame.answer > actual.range)) frame.answer = actual.range;
        }
        if (clampToSlip) {
            if (!(frame.answer > actual.range)) frame.answer = actual.range;
            if (!(frame.answer < rdata_008A0DBC)) {
                frame.answer = rdata_008A0DBC;
            }
        }
        if (!(frame.answer < rdata_008A0DBC)) {
            frame.answer = rdata_008A0DBC;
        }
        // The remembered F32 value must not replace the wide ST0 result.
        own.rememberedRange = frame.answer;
        return frame.answer;
    });
}

math::Calculation RacerSteeringContext::CalculateMaximumSteering(RacerSteeringRangeArguments& actual) {
    return math::WithPrecision([&]<class Real>() -> math::Calculation {
        RacerSteeringRangeFrame frame;
        if (!PrepareSteeringRange(frame, actual)) return frame.answer;
        BoostSteeringRange(frame, actual);
        TuneSteeringRange(frame, actual);
        return PublishSteeringRange(frame, actual);
    });
}


} // namespace nfs::car
#endif
