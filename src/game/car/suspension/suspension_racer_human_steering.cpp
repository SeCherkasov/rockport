#if defined(__i386__)
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/car/suspension/suspensionracer.h"
#include "game/car/suspension/chassis_state.h"
#include "game/math/sampling/average_window.h"
#include "game/sim/clock.h"
#include "core/hook.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
long double NFS_THISCALL TableGetValue_6533b0(const void*, float);
}

namespace nfs::car {

// Both native entries reuse their physical input-pointer home as F32 scratch.
union __attribute__((may_alias)) RacerSteeringInput {
    ChassisState* volatile state;
    volatile float value;
    volatile unsigned bits;
};
static_assert(sizeof(RacerSteeringInput) == 4);

struct RacerHumanSteeringFrame {
    ChassisState* state;
    unsigned demandBits;
    unsigned sampleBits;
    ChassisStateScalar wrapped;
    ChassisStateScalar scale;
    ChassisStateScalar ceiling;
    int driverKind;
};

namespace {
using GetFn = void* NFS_THISCALL(void*);
using EnabledFn = unsigned char NFS_THISCALL(void*);
using KindFn = int NFS_THISCALL(void*);
struct GetHolderTable { unsigned char unk_00[0x20]; GetFn* get; };
struct GetDriverTable { unsigned char unk_00[0x3c]; GetFn* get; };
struct DriverTable {
    unsigned char unk_00[0xc];
    EnabledFn* enabled;
    KindFn* kind;
};
struct __attribute__((may_alias)) SteeringAttributes {
    unsigned char unk_00[0x48];
    volatile unsigned scaleBits;
};
struct __attribute__((may_alias)) HumanSteeringStorage {
    unsigned char unk_00[0x34];
    void* volatile controls;
    unsigned char unk_38[0x68];
    SteeringAttributes* volatile attributes;
    unsigned char unk_a4[0x54];
    volatile float blend;
    unsigned char unk_fc[0x20];
    volatile unsigned angleBits;
    unsigned char unk_120[0x10];
    union { volatile float previousSample; volatile unsigned previousSampleBits; };
    unsigned char unk_134[0xc];
    volatile float smoothedDemand;
    unsigned char unk_144[0x34];
    volatile float smoothedRate;
};
static_assert(offsetof(HumanSteeringStorage, controls) == 0x34);
static_assert(offsetof(HumanSteeringStorage, attributes) == 0xa0);
static_assert(offsetof(HumanSteeringStorage, blend) == 0xf8);
static_assert(offsetof(HumanSteeringStorage, angleBits) == 0x11c);
static_assert(offsetof(HumanSteeringStorage, previousSample) == 0x130);
static_assert(offsetof(HumanSteeringStorage, smoothedDemand) == 0x140);
static_assert(offsetof(HumanSteeringStorage, smoothedRate) == 0x178);
static_assert(offsetof(SteeringAttributes, scaleBits) == 0x48);
static_assert(offsetof(DriverTable, kind) == 0x10);

HumanSteeringStorage& Storage(SuspensionRacer& self) {
    return reinterpret_cast<HumanSteeringStorage&>(self);
}
template<class Table> Table& TableOf(void* self) {
    return **reinterpret_cast<Table* volatile*>(self);
}
const volatile float& Constant(unsigned address) {
    return *reinterpret_cast<const volatile float*>(address);
}
math::AverageWindow& Window(SuspensionRacer& self, unsigned offset) {
    return *reinterpret_cast<math::AverageWindow*>(
        reinterpret_cast<unsigned char*>(&self) + offset);
}
unsigned Bits(float value) { return __builtin_bit_cast(unsigned, value); }
float Value(unsigned word) { return __builtin_bit_cast(float, word); }

unsigned AbsoluteKey(const volatile float& value) {
    volatile float key;
    asm volatile("flds %1\n\tfabs\n\tfstps %0"
                 : "=m"(key) : "m"(value) : "st", "memory");
    return Bits(key);
}

// Preserve MOV/PUSH keys, including the unsampled input+48 word. This boundary
// only changes the C++ formal type; the accepted thiscall1 table entry sees
// the same ECX and physical F32 word, and returns its original wide ST0.
__attribute__((naked, noipa)) long double NFS_THISCALL
SampleGraphRaw(const void*, unsigned) {
    asm volatile("jmp %P0" : : "i"(&math::TableGetValue_6533b0) : "memory");
}
long double SampleGraph(unsigned address, unsigned keyBits) {
    return SampleGraphRaw(reinterpret_cast<const void*>(address), keyBits);
}
}  // namespace

long double SuspensionRacer::CalculateSteeringSpeed(RacerSteeringInput& actual) {
    ChassisState* state = actual.state;
    asm volatile("" : "+r"(state) : : "memory");
    HumanSteeringStorage& own = Storage(*this);
    // Native overwrites S+4 before the clock call, then reloads that word.
    actual.value = (static_cast<long double>(state->steering.value) -
                    own.previousSample) / state->step.value;
    volatile float stamp = sim::SimulationClock::ElapsedSeconds();
    volatile float sample = SampleGraph(NFS_AT_INT(data_008F8F80),
                                       AbsoluteKey(actual.value));
    Window(*this, 0x16c).Record(Bits(sample), Bits(stamp));

    const unsigned speedKey = state->dampingAxisX.bits[2];
    const long double speedResponse = SampleGraph(NFS_AT_INT(data_008F8F6C), speedKey);
    // Native reuses the same S+4 scratch for this second F32 publication.
    actual.value = speedResponse * Constant(NFS_AT_INT(rdata_008AAD30)) *
                   own.smoothedRate;
    const long double response = SampleGraph(NFS_AT_INT(data_008F8F94),
                                            AbsoluteKey(own.smoothedDemand));
    return response * actual.value;
}

int SuspensionRacer::DriverSteeringKind() {
    void* const controls = Storage(*this).controls;
    void* const holder = TableOf<GetHolderTable>(controls).get(controls);
    if (holder == nullptr) return 0;
    void* const driver = TableOf<GetDriverTable>(holder).get(holder);
    if (driver == nullptr || TableOf<DriverTable>(driver).enabled(driver) == 0) return 0;
    return TableOf<DriverTable>(driver).kind(driver);
}

void SuspensionRacer::PrepareHumanSteering(RacerHumanSteeringFrame& frame,
                                          RacerSteeringInput& actual) {
    frame.state = actual.state;
    asm volatile("" : "+r"(frame.state) : : "memory");
    frame.demandBits = frame.state->steering.bits;
    frame.sampleBits = frame.demandBits;
    frame.wrapped.bits = Storage(*this).angleBits;
    if (frame.wrapped.value >= Constant(NFS_AT_INT(rdata_008AAD30))) {
        frame.wrapped.value = static_cast<long double>(frame.wrapped.value) -
                              Constant(NFS_AT_INT(sharedDegreesPerTurn));
    }
    // The scale is captured before any holder/driver callback.
    frame.scale.bits = Storage(*this).attributes->scaleBits;
    frame.driverKind = DriverSteeringKind();
}

void SuspensionRacer::LimitHumanSteering(RacerHumanSteeringFrame& frame,
                                        RacerSteeringInput& actual) {
    const long double maximum = MaximumSteeringEntry(
        this, frame.state, frame.driverKind);
    const long double raw = maximum * frame.scale.value * Value(frame.demandBits);
    // Low uses the retained wide product; high uses the first S+4 F32 store.
    actual.value = raw;
    if (!(raw > Constant(NFS_AT_INT(rdata_008AB694)))) {
        frame.ceiling.value = Constant(NFS_AT_INT(rdata_008AB694));
    } else if (Constant(NFS_AT_INT(rdata_008A0DBC)) < actual.value) {
        frame.ceiling.value = Constant(NFS_AT_INT(rdata_008A0DBC));
    } else {
        frame.ceiling.value = actual.value;
    }
    actual.value = frame.ceiling.value;
}

void SuspensionRacer::AdvanceHumanSteering(RacerHumanSteeringFrame& frame,
                                          RacerSteeringInput& actual) {
    if (frame.driverKind != 0) return;
    volatile float response = SampleGraph(NFS_AT_INT(data_008F8EE0), frame.demandBits);
    frame.sampleBits = Bits(response);
    const long double rate = CalculateSteeringSpeedEntry(this, frame.state);
    const long double step = rate * frame.scale.value * frame.state->step.value;
    volatile float up = static_cast<long double>(frame.wrapped.value) + step;
    const long double down = static_cast<long double>(frame.wrapped.value) - step;
    const long double raised = frame.ceiling.value > down ?
                               static_cast<long double>(frame.ceiling.value) : down;
    const long double band = static_cast<long double>(up) < raised ?
                             static_cast<long double>(up) : raised;
    actual.value = band;
    // Native compares the retained band after publishing its narrowed word.
    if (__builtin_fabsl(band) < Constant(NFS_AT_INT(sharedFloatZero))) {
        actual.bits = 0;
    }
}

void SuspensionRacer::PublishHumanSteering(RacerHumanSteeringFrame& frame,
                                          RacerSteeringInput& actual) {
    HumanSteeringStorage& own = Storage(*this);
    bool blend = own.blend > Constant(NFS_AT_INT(sharedFloatZero));
    // Complete the native comparison before publishing either steering word.
    asm volatile("" : "+q"(blend) : : "memory");
    const unsigned sample = frame.sampleBits;
    const unsigned angle = actual.bits;
    own.previousSampleBits = sample;
    own.angleBits = angle;
    if (blend) {
        // Both the state demand and blend coefficient are fresh after stores.
        actual.value = (static_cast<long double>(frame.state->steering.value) *
                        Constant(NFS_AT_INT(rdata_008AADE8)) - actual.value) *
                       own.blend + actual.value;
    }
}

long double SuspensionRacer::DoHumanSteering(RacerSteeringInput& actual) {
    RacerHumanSteeringFrame frame;
    PrepareHumanSteering(frame, actual);
    LimitHumanSteering(frame, actual);
    AdvanceHumanSteering(frame, actual);
    PublishHumanSteering(frame, actual);
    volatile float stamp = sim::SimulationClock::ElapsedSeconds();
    const unsigned sample = Storage(*this).previousSampleBits;
    Window(*this, 0x134).Record(sample, Bits(stamp));
    return static_cast<long double>(actual.value) *
           Constant(NFS_AT_INT(sharedTurnsPerDegree));
}

namespace {
__attribute__((force_align_arg_pointer)) long double
SteeringSpeedBorrowed(SuspensionRacer* self, RacerSteeringInput* actual) {
    return self->CalculateSteeringSpeed(*actual);
}
__attribute__((force_align_arg_pointer)) long double
HumanSteeringBorrowed(SuspensionRacer* self, RacerSteeringInput* actual) {
    return self->DoHumanSteering(*actual);
}
}  // namespace

__attribute__((naked, noipa)) long double NFS_THISCALL
SuspensionRacer::CalculateSteeringSpeedEntry(void*, const void*) {
    asm volatile("leal 4(%%esp), %%eax\n\t"
                 "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\taddl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 : : "i"(&SteeringSpeedBorrowed) : "memory");
}
__attribute__((naked, noipa)) long double NFS_THISCALL
SuspensionRacer::HumanSteeringEntry(void*, void*) {
    asm volatile("leal 4(%%esp), %%eax\n\t"
                 "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\taddl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 : : "i"(&HumanSteeringBorrowed) : "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x0068ec70, nfs::car::SuspensionRacer::CalculateSteeringSpeedEntry);
NFS_DIAGNOSTIC_CODE(0x0068ec70, nfs::car::SuspensionRacer::CalculateSteeringSpeedEntry);
NFS_BIND_CODE(0x0069e820, nfs::car::SuspensionRacer::HumanSteeringEntry);
NFS_DIAGNOSTIC_CODE(0x0069e820, nfs::car::SuspensionRacer::HumanSteeringEntry);

#else
#include "game/car/suspension/racer_steering_arithmetic.h"
#include "game/sim/clock.h"
namespace nfs::math { void TransformVector_401670(const void*,const void*,void*); }
namespace nfs::car {
using namespace racer_detail;
// Both native entries reuse their physical input-pointer home as F32 scratch.
namespace {
struct GetHolderTable { void*(*get)(void*); };
struct GetDriverTable { void*(*get)(void*); };
using DriverTable=RacerSteeringDriverTable;
using HumanSteeringStorage=RacerSteeringContext;
HumanSteeringStorage& Storage(RacerSteeringContext& self) { return self; }
math::AverageWindow& Window(RacerSteeringContext& self,unsigned offset) { return offset==0x134 ? self.demandWindow:self.rateWindow; }
unsigned Bits(float value) { return std::bit_cast<unsigned>(value); }
float Value(unsigned bits) { return std::bit_cast<float>(bits); }
}  // namespace

math::Calculation RacerSteeringContext::CalculateSteeringSpeed(RacerSteeringInput& actual) {
    return math::WithPrecision([&]<class Real>() -> math::Calculation {
        ChassisState* state = actual.state;
        asm volatile("" : "+r"(state) : : "memory");
        HumanSteeringStorage& own = Storage(*this);
        // Native overwrites S+4 before the clock call, then reloads that word.
        actual.value = (static_cast<Real>(state->steering.value) -
                        own.previousSample) / state->step.value;
        volatile float stamp = sim::SimulationClock::ElapsedSeconds();
        volatile float sample = SampleGraph(*this,RacerSteeringGraph::Rate,
                                           AbsoluteKey(actual.value));
        Window(*this, 0x16c).Record(Bits(sample), Bits(stamp));

        const unsigned speedKey = state->dampingAxisX.bits[2];
        const Real speedResponse = SampleGraph(*this,RacerSteeringGraph::Speed, speedKey);
        // Native reuses the same S+4 scratch for this second F32 publication.
        actual.value = speedResponse * rdata_008AAD30 *
                       own.smoothedRate;
        const Real response = SampleGraph(*this,RacerSteeringGraph::HumanRate,
                                                AbsoluteKey(own.smoothedDemand));
        return response * actual.value;
    });
}

int RacerSteeringContext::DriverSteeringKind() {
    return math::WithPrecision([&]<class Real>() -> int {
        void* const controls = Storage(*this).controls;
        void* const holder = TableOf<GetHolderTable>(controls).get(controls);
        if (holder == nullptr) return 0;
        void* const driver = TableOf<GetDriverTable>(holder).get(holder);
        if (driver == nullptr || TableOf<DriverTable>(driver).enabled(driver) == 0) return 0;
        return TableOf<DriverTable>(driver).kind(driver);
    });
}

void RacerSteeringContext::PrepareHumanSteering(RacerHumanSteeringFrame& frame,
                                          RacerSteeringInput& actual) {
    return math::WithPrecision([&]<class Real>() -> void {
        frame.state = actual.state;
        asm volatile("" : "+r"(frame.state) : : "memory");
        frame.demandBits = frame.state->steering.bits;
        frame.sampleBits = frame.demandBits;
        frame.wrapped.bits = Storage(*this).angleBits;
        if (frame.wrapped.value >= rdata_008AAD30) {
            frame.wrapped.value = static_cast<Real>(frame.wrapped.value) -
                                  sharedDegreesPerTurn;
        }
        // The scale is captured before any holder/driver callback.
        frame.scale.bits = Storage(*this).attributes->scaleBits;
        frame.driverKind = DriverSteeringKind();
    });
}

void RacerSteeringContext::LimitHumanSteering(RacerHumanSteeringFrame& frame,
                                        RacerSteeringInput& actual) {
    return math::WithPrecision([&]<class Real>() -> void {
        const Real maximum = MaximumSteeringEntry(
            this, frame.state, frame.driverKind);
        const Real raw = maximum * frame.scale.value * Value(frame.demandBits);
        // Low uses the retained wide product; high uses the first S+4 F32 store.
        actual.value = raw;
        if (!(raw > rdata_008AB694)) {
            frame.ceiling.value = rdata_008AB694;
        } else if (rdata_008A0DBC < actual.value) {
            frame.ceiling.value = rdata_008A0DBC;
        } else {
            frame.ceiling.value = actual.value;
        }
        actual.value = frame.ceiling.value;
    });
}

void RacerSteeringContext::AdvanceHumanSteering(RacerHumanSteeringFrame& frame,
                                          RacerSteeringInput& actual) {
    return math::WithPrecision([&]<class Real>() -> void {
        if (frame.driverKind != 0) return;
        volatile float response = SampleGraph(*this,RacerSteeringGraph::HumanDemand, frame.demandBits);
        frame.sampleBits = Bits(response);
        const Real rate = CalculateSteeringSpeedEntry(this, frame.state);
        const Real step = rate * frame.scale.value * frame.state->step.value;
        volatile float up = static_cast<Real>(frame.wrapped.value) + step;
        const Real down = static_cast<Real>(frame.wrapped.value) - step;
        const Real raised = frame.ceiling.value > down ?
                                   static_cast<Real>(frame.ceiling.value) : down;
        const Real band = static_cast<Real>(up) < raised ?
                                 static_cast<Real>(up) : raised;
        actual.value = band;
        // Native compares the retained band after publishing its narrowed word.
        if (std::fabs(band) < sharedFloatZero) {
            actual.bits = 0;
        }
    });
}

void RacerSteeringContext::PublishHumanSteering(RacerHumanSteeringFrame& frame,
                                          RacerSteeringInput& actual) {
    return math::WithPrecision([&]<class Real>() -> void {
        HumanSteeringStorage& own = Storage(*this);
        bool blend = own.blend > sharedFloatZero;
        // Complete the native comparison before publishing either steering word.
        asm volatile("" : "+q"(blend) : : "memory");
        const unsigned sample = frame.sampleBits;
        const unsigned angle = actual.bits;
        own.previousSampleBits = sample;
        own.angleBits = angle;
        if (blend) {
            // Both the state demand and blend coefficient are fresh after stores.
            actual.value = (static_cast<Real>(frame.state->steering.value) *
                            rdata_008AADE8 - actual.value) *
                           own.blend + actual.value;
        }
    });
}

math::Calculation RacerSteeringContext::DoHumanSteering(RacerSteeringInput& actual) {
    return math::WithPrecision([&]<class Real>() -> math::Calculation {
        RacerHumanSteeringFrame frame;
        PrepareHumanSteering(frame, actual);
        LimitHumanSteering(frame, actual);
        AdvanceHumanSteering(frame, actual);
        PublishHumanSteering(frame, actual);
        volatile float stamp = sim::SimulationClock::ElapsedSeconds();
        const unsigned sample = Storage(*this).previousSampleBits;
        Window(*this, 0x134).Record(sample, Bits(stamp));
        return static_cast<Real>(actual.value) *
               sharedTurnsPerDegree;
    });
}


} // namespace nfs::car
#endif
