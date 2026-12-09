#if defined(__x86_64__)
#include "game/car/damage/damagevehicle.h"
namespace nfs::car {
DamageImpactResult DamageVehicle::OnImpact(const DamageImpact& impact) { return ApplyVehicleImpact(*this, impact); }
DamageImpactResult DamageRacer::OnImpact(const DamageImpact& impact) { return ApplyVehicleImpact(*this, impact); }
}
#else
#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/car/damage/damagevehicle.h"

#include "core/hook.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/car/damage/damage_zone_catalog.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/message/events/event_record_storage.h"
#include "game/sim/clock.h"
#include "game/sim/registered_interface.h"
#include "platform/runtime_cleanup.h"
#include "game/car/original_data/objects.h"
#include "game/init/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib { long double Sim_DistanceToCamera(const void*); }
namespace nfs::memory { void* BumpAllocate(unsigned); }

namespace nfs::car {
namespace {
using Word = unsigned __attribute__((may_alias));
using Float = float __attribute__((may_alias));
unsigned Address(const volatile void* value) { return reinterpret_cast<unsigned>(value); }
unsigned Read(unsigned address) { return *reinterpret_cast<const volatile Word*>(address); }
const volatile Float& Scalar(unsigned address) {
    return *reinterpret_cast<const volatile Float*>(address);
}
void Store(unsigned address, unsigned value) {
    *reinterpret_cast<volatile Word*>(address) = value;
}
const volatile Float& Zero() { return Scalar(NFS_AT_INT(sharedFloatZero)); }
const volatile Float& One() { return Scalar(NFS_AT_INT(sharedUnitAndBaseInterface, 0)); }

template<class Function>
Function* Slot(void* object, unsigned offset) {
    return reinterpret_cast<Function*>(Read(Read(Address(object)) + offset));
}
using PointerReply = void* NFS_THISCALL(void*);
using KindReply = int NFS_THISCALL(void*);
using ByteReply = unsigned char NFS_THISCALL(void*);
using FillDimensions = void NFS_THISCALL(void*, float*);
using TransformPoint = void NFS_THISCALL(void*, float*, unsigned);
using BindSmackable = attrib::CollectionHandle* NFS_THISCALL(
    attrib::CollectionHandle*, const void*);
using ZoneFactors = const float* NFS_THISCALL(void*, unsigned);
using FindSystem = void* NFS_THISCALL(void*, unsigned);
using ProcessStimulus = unsigned char NFS_THISCALL(
    void*, unsigned, float, void*, int);

// These tests use ordered FCOM, including its QNaN exception behavior.
bool Greater(long double left, long double right) __attribute__((noipa));
bool Greater(long double left, long double right) {
    unsigned short status;
    asm volatile("fldt %[right]\n\tfldt %[left]\n\tfcompp\n\tfnstsw %%ax"
        : "=a"(status) : [left] "m"(left), [right] "m"(right)
        : "st", "st(1)", "memory");
    return (status & 0x4100u) == 0;
}
bool Less(long double left, long double right) __attribute__((noipa));
bool Less(long double left, long double right) {
    unsigned short status;
    asm volatile("fldt %[right]\n\tfldt %[left]\n\tfcompp\n\tfnstsw %%ax"
        : "=a"(status) : [left] "m"(left), [right] "m"(right)
        : "st", "st(1)", "memory");
    return __builtin_parity((status >> 8) & 5u) != 0;
}

unsigned ReachStatus(unsigned reply, const volatile Float& reach, volatile Float& saved) {
    asm volatile("flds %[reach]\n\tfsts %[saved]\n\tfcomps %[zero]\n\tfnstsw %%ax"
        : "+a"(reply), [saved] "=m"(saved)
        : [reach] "m"(reach), [zero] "m"(Zero()) : "st", "memory");
    return reply;
}
unsigned ScaleStatus(unsigned reply, const volatile Float& scale, volatile Float& saved) {
    asm volatile("flds %[scale]\n\tfmuls " NFS_ASM_AT(sharedMillisecondsPerSecond, +0x0, 0x00894200) "\n\t"
                 "fsts %[saved]\n\tfcomps %[zero]\n\tfnstsw %%ax"
        : "+a"(reply), [saved] "=m"(saved)
        : [scale] "m"(scale), [zero] "m"(Zero()) : "st", "memory");
    return reply;
}

// FDIV must consume the shared scale home before the second-factor store.
// FST rounds the ratio home while the returned value remains extended.
long double DivideAndRecordRatio(long double impulse, const volatile Float& scale,
        unsigned secondFactor, volatile Word& factorHome, volatile Float& ratioHome)
        __attribute__((noipa));
long double DivideAndRecordRatio(long double impulse, const volatile Float& scale,
        unsigned secondFactor, volatile Word& factorHome, volatile Float& ratioHome) {
    long double ratio;
    asm volatile("fldt %[impulse]\n\tfdivs %[scale]\n\t"
                 "movl %[second],%[factor]\n\tfsts %[rounded]\n\tfstpt %[ratio]"
        : [factor] "=m"(factorHome), [rounded] "=m"(ratioHome), [ratio] "=m"(ratio)
        : [impulse] "m"(impulse), [scale] "m"(scale), [second] "r"(secondFactor)
        : "st", "memory");
    return ratio;
}

// Sim::DistanceToCamera also leaves a physical EAX. FNSTSW changes AX only;
// do not synthesize the high word on the early distance exit.
unsigned DistanceStatus(const void*, const volatile Float*) __attribute__((naked, noipa));
unsigned DistanceStatus(const void*, const volatile Float*) {
    asm volatile("push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t"
                 ".cfi_offset 5,-8\n\tmov %%esp,%%ebp\n\t"
                 ".cfi_def_cfa_register 5\n\tmov 8(%%ebp),%%eax\n\tpush %%eax\n\t"
                 "call %c[distance]\n\tadd $4,%%esp\n\t"
                 "mov 12(%%ebp),%%edx\n\tfcomps (%%edx)\n\tfnstsw %%ax\n\t"
                 "pop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : [distance] "i"(&attrib::Sim_DistanceToCamera) : "memory");
}

// The damage-visuals gate may define AL only. Seed EAX with the table just
// as the native CALL [EAX+2C] does and preserve its complete physical reply.
unsigned VisualDamageReply(void* owner) __attribute__((noipa, force_align_arg_pointer));
unsigned VisualDamageReply(void* owner) {
    unsigned reply;
    asm volatile("mov (%%ecx),%%eax\n\tcall *0x2c(%%eax)"
        : "=a"(reply), "+c"(owner) : : "edx", "cc", "memory");
    return reply;
}
}  // namespace

struct DamageVehicle::Impact {
    DamageVehicle* self;
    volatile Word* arguments;
    Word* frame;
    volatile int cleanupState = -1;
    unsigned reply = 0;
    void* system = nullptr;
    unsigned timeWord = 0;

    // frame is the original ESP-84. These overlapping homes are reused at
    // the same native phases: reach/scale/ratio, factor/event/time, and
    // smackable handle/system-name. Vector storage stays adjacent to sizes.
    volatile Float& Scale() { return *reinterpret_cast<volatile Float*>(frame + 5); }
    volatile Float& Factor() { return *reinterpret_cast<volatile Float*>(frame + 6); }
    float* Point() { return reinterpret_cast<float*>(frame + 7); }
    float* Dimensions() { return reinterpret_cast<float*>(frame + 10); }
    attrib::CollectionHandle* Handle() {
        return reinterpret_cast<attrib::CollectionHandle*>(frame + 13);
    }
    unsigned* Name() { return frame + 13; }
    void* Body() { return reinterpret_cast<void*>(Read(Address(self) + 0x90)); }
    unsigned Parameters() { return Read(Address(self) + 0x78); }
    void* Context() { return reinterpret_cast<void*>(Address(self) + 0x60); }
    float Time() { float value; __builtin_memcpy(&value, &timeWord, 4); return value; }

    bool WithinCameraRange() __attribute__((noipa));
    bool IgnoreOther() __attribute__((noipa));
    unsigned ClassifyZone() __attribute__((noipa));
    void MeasureImpact() __attribute__((noipa));
    void AccumulateDamage() __attribute__((noipa));
    void EmitStimuli() __attribute__((noipa));
    unsigned ApplyDamageSteps() __attribute__((noipa));
    void Stimulus(unsigned key, int kind = 2) {
        CodeAt<ProcessStimulus>(0x00645a40u)(system, key, Time(), Context(), kind);
    }
    static void Run(void*) __attribute__((noipa));
    static void DiscardEvent(void*) __attribute__((noipa));
};

bool DamageVehicle::Impact::WithinCameraRange() {
    const unsigned parameters = Parameters();
    reply = ReachStatus(parameters, Scalar(parameters + 0x58), Scale());
    if ((reply & 0x4100u) != 0) return true;
    void* const body = Body();
    const void* const position = Slot<PointerReply>(body, 0x20)(body);
    reply = DistanceStatus(position, &Scale());
    return (reply & 0x4100u) != 0;
}

bool DamageVehicle::Impact::IgnoreOther() {
    void* const other = reinterpret_cast<void*>(arguments[5]);
    if (other == nullptr || Slot<KindReply>(other, 4)(other) != 2) return false;
    const void* const source = Slot<PointerReply>(other, 0x44)(other);
    CodeAt<BindSmackable>(0x00407cc0u)(Handle(), source);
    const unsigned char ignore = *reinterpret_cast<const volatile unsigned char*>(
        Handle()->base + 0x1c);
    // No own state0 arm exists between bind and release in 69C030. The
    // constructor's internal unwind remains the accepted provider boundary.
    cleanupState = -1;
    reply = attrib::HandleReleaseWithReply(Handle());
    return ignore != 0;
}

unsigned DamageVehicle::Impact::ClassifyZone() {
    const unsigned half = arguments[0];
    const long double scale = Scalar(NFS_AT_INT(sharedGeneralHalf, 0));
    const long double depth = static_cast<long double>(Dimensions()[2]) * scale;
    if (Less(depth, Scalar(half + 8))) {
        const long double width = static_cast<long double>(Dimensions()[0]) * scale;
        if (Less(width, Scalar(half)) &&
            Less(Point()[0], Scalar(NFS_AT_INT(rdata_008AB588)))) return 5;
        if (Greater(-width, Scalar(half)) &&
            Greater(Point()[0], Scalar(NFS_AT_INT(sharedFloat0p8)))) return 4;
        return 0;
    }
    if (Greater(-depth, Scalar(half + 8))) {
        const long double width = static_cast<long double>(Dimensions()[0]) * scale;
        if (Less(width, Scalar(half)) &&
            Less(Point()[0], Scalar(NFS_AT_INT(rdata_008AB588)))) return 7;
        if (Greater(-width, Scalar(half)) &&
            Greater(Point()[0], Scalar(NFS_AT_INT(sharedFloat0p8)))) return 6;
        return 1;
    }
    const long double height = static_cast<long double>(Dimensions()[1]) * scale;
    if (Less(height, Scalar(half + 4)) &&
        Less(Point()[1], Scalar(NFS_AT_INT(rdata_008AB588)))) return 8;
    if (Greater(-height, Scalar(half + 4)) &&
        Greater(Point()[1], Scalar(NFS_AT_INT(sharedFloat0p8)))) return 9;
    return Greater(Scalar(half), Zero()) ? 3u : 2u;
}

void DamageVehicle::Impact::MeasureImpact() {
    void* body = Body();
    Slot<FillDimensions>(body, 0x48)(body, Dimensions());
    const unsigned point = arguments[1];
    // Native copies three raw words, retaining NaN payloads and signed zero.
    const unsigned first = Read(point), second = Read(point + 4), third = Read(point + 8);
    Store(Address(Point()) + 4, second);
    Store(Address(Point()) + 8, third);
    body = Body();
    Store(Address(Point()), first);
    Slot<TransformPoint>(body, 0xa4)(body, Point(), 0);
    arguments[1] = ClassifyZone();
    const float* const factors = CodeAt<ZoneFactors>(0x0068cab0u)(self, arguments[1]);
    const long double firstFactor = Scalar(Address(factors));
    const long double impulse = Scalar(Address(arguments) + 8);
    const unsigned secondFactor = Read(Address(factors) + 4);
    const long double ratio = DivideAndRecordRatio(impulse, Scale(), secondFactor,
        *reinterpret_cast<volatile Word*>(frame + 6), Scale());
    const int count = math::IntegerConversion::ToInt32(ratio * firstFactor);
    arguments[0] = static_cast<unsigned>(count < 6 ? count : 6);
    arguments[2] = static_cast<unsigned>(count < 2 ? count : 2);
}

void DamageVehicle::Impact::AccumulateDamage() {
    const unsigned parameters = Parameters();
    const unsigned hardness = Read(parameters + 0x64);
    Store(Address(frame + 4), hardness);
    if (!Greater(Scalar(Address(frame + 4)), Zero())) return;
    if (!Less(self->totaledDamage, One())) return;
    const long double inverse = static_cast<long double>(One()) / Scalar(Address(frame + 4));
    const long double added = static_cast<long double>(Scale()) * inverse * Factor();
    Scale() = added; // Native FSTP rounds this term before the threshold comparison.
    const long double limit = inverse * Scalar(parameters + 0x54);
    if (!Greater(Scale(), limit)) return;
    const long double total = static_cast<long double>(Scale()) + self->totaledDamage;
    self->totaledDamage = total; // FST store; compare the extended sum, not this reload.
    if (!Greater(total, One())) return;
    void* const event = memory::BumpAllocate(0xcu);
    Store(Address(frame + 6), Address(event));
    cleanupState = 1;
    if (event != nullptr) {
        const unsigned behavior = Read(Address(self) + 0x34);
        const unsigned token = Read(behavior + 8);
        message::EventRecordStorage::InitializeOne(event,
            NFS_AT_INT(rdata_008A76C4,
                __builtin_offsetof(copy::Rdata_008A76C4, field_0C)),
            reinterpret_cast<void*>(token));
    }
    cleanupState = -1;
}

void DamageVehicle::Impact::EmitStimuli() {
    Factor() = sim::SimulationClock::ElapsedSeconds();
    const unsigned behavior = Read(Address(self) + 0x34);
    void* const owner = reinterpret_cast<void*>(behavior);
    void* const sequencer = Slot<PointerReply>(owner, 0x74)(owner);
    timeWord = Read(Address(frame + 6));
    if (sequencer == nullptr) return;
    const unsigned* const name = DamageZoneCatalog::ReadSystemName(Name(), arguments[1]);
    system = Slot<FindSystem>(sequencer, 0x28)(sequencer, Read(Address(name) + 8));
    if (system == nullptr) return;
    Stimulus(0x1ea131b8u);
    void* const other = reinterpret_cast<void*>(arguments[5]);
    if (other != nullptr) {
        // Find publishes into actual S24; keep the original other receiver for
        // its later +24 call, and reload the published interface after stimulus.
        if (static_cast<sim::RegisteredInterface*>(other)->FindAndPublishKey(
                CodeAddress(0x004040e0u), arguments + 5) != 0) {
            Stimulus(0x1e3a3751u);
            void* const found = reinterpret_cast<void*>(arguments[5]);
            const int kind = Slot<KindReply>(found, 0x58)(found);
            if (kind == 2) Stimulus(0xe8d20c6bu, kind);
            if (Slot<ByteReply>(other, 0x24)(other) != 0) Stimulus(0xb13e6c7eu);
        }
    }
    for (int index = 0; index < static_cast<int>(arguments[0]); ++index) {
        const unsigned* const key = DamageZoneCatalog::ReadImpactStimulus(
            const_cast<unsigned*>(arguments + 5), static_cast<unsigned>(index));
        Stimulus(Read(Address(key)));
    }
}

unsigned DamageVehicle::Impact::ApplyDamageSteps() {
    reply = arguments[2];
    if (static_cast<int>(reply) <= 0) return reply;
    auto* const activeOwner = system != nullptr
        ? reinterpret_cast<DamageVehicle*>(Read(Address(frame + 3))) : self;
    reply = VisualDamageReply(activeOwner);
    if ((reply & 0xffu) == 0) return reply;
    reply = arguments[1];
    const unsigned shift = reply * 3u;
    unsigned taken = (activeOwner->zoneDamage >> (shift & 31u)) & 7u;
    arguments[5] = shift;
    if (taken >= 6) return reply;
    const int steps = static_cast<int>(arguments[2]);
    if (steps <= static_cast<int>(taken)) return reply;
    if (system != nullptr) {
        while (static_cast<int>(taken) < steps) {
            const unsigned* const key = DamageZoneCatalog::ReadDamageStimulus(
                const_cast<unsigned*>(arguments + 1), taken);
            void* const currentContext = reinterpret_cast<void*>(
                Read(Address(frame + 3)) + 0x60);
            CodeAt<ProcessStimulus>(0x00645a40u)(system, Read(Address(key)),
                Time(), currentContext, 2);
            ++taken;
        }
    }
    // The shift home and zone word are fresh after all callbacks. Native x86
    // variable shifts mask CL to five bits, including callback-mutated homes.
    const unsigned finalShift = arguments[5] & 31u;
    auto* const finalOwner = reinterpret_cast<DamageVehicle*>(Read(Address(frame + 3)));
    const unsigned current = finalOwner->zoneDamage;
    finalOwner->zoneDamage = (current & ~(7u << finalShift)) |
        ((static_cast<unsigned>(steps) & 7u) << finalShift);
    return Address(finalOwner);
}

void DamageVehicle::Impact::Run(void* payload) {
    auto& impact = *static_cast<Impact*>(payload);
    if (!impact.WithinCameraRange() || impact.IgnoreOther()) return;
    const unsigned parameters = impact.Parameters();
    impact.reply = ScaleStatus(parameters, Scalar(parameters + 0x60), impact.Scale());
    if ((impact.reply & 0x4100u) != 0) return;
    impact.MeasureImpact();
    impact.AccumulateDamage();
    impact.EmitStimuli();
    impact.reply = impact.ApplyDamageSteps();
}
void DamageVehicle::Impact::DiscardEvent(void* payload) {
    auto& impact = *static_cast<Impact*>(payload);
    if (impact.cleanupState != 1) return;
    impact.cleanupState = -1;
    using RemoveCharge = void(void*, unsigned);
    CodeAt<RemoveCharge>(0x00627420u)(reinterpret_cast<void*>(Read(Address(impact.frame + 6))), 0xcu);
}

unsigned DamageVehicle::OnImpactIncoming(DamageVehicle* self,
        volatile unsigned* arguments, unsigned* frame) {
    Impact impact{self, arguments, frame};
    platform::RunWithRuntimeCleanup(Impact::Run, Impact::DiscardEvent, &impact);
    return impact.reply;
}
unsigned NFS_THISCALL DamageVehicle::OnImpactEntry(DamageVehicle*, unsigned,
        unsigned, unsigned, unsigned, unsigned, void*) {
    // Actual S4/S8/S12/S24 are reused by native as output/counter homes.
    // Keep the exposed local vector, dimensions, handle/name and event cells
    // at original ESP-56/-44/-32/-60 respectively.
    asm volatile("sub $84,%%esp\n\t.cfi_adjust_cfa_offset 84\n\t"
                 "mov %%ecx,12(%%esp)\n\tmov %%esp,%%edx\n\t"
                 "lea 88(%%esp),%%eax\n\tpush %%edx\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tpush %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
                 "add $96,%%esp\n\t.cfi_adjust_cfa_offset -96\n\tret $24"
        : : [body] "i"(&DamageVehicle::OnImpactIncoming) : "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x0069c030, nfs::car::DamageVehicle::OnImpactEntry);
NFS_DIAGNOSTIC_CODE(0x0069c030, nfs::car::DamageVehicle::OnImpactEntry);
#endif
