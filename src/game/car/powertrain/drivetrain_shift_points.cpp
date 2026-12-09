#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/car/powertrain/drivetrain_shift_points.h"
#include "game/car/powertrain/engine_drivetrain.h"
#include "game/car/powertrain/enginespline.h"
#include "game/attrib/collections/array.h"
#include "game/attrib/instances/attrib.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"
#include <bit>

namespace nfs::attrib {
long double Physics_Info_Torque(void*, float);
void* DefaultValuePtr(unsigned);
}
namespace nfs::car {
namespace {
using Word = unsigned __attribute__((may_alias));
using Float = float __attribute__((may_alias));
unsigned Read(unsigned base, unsigned offset) {
    return *reinterpret_cast<const volatile Word*>(base + offset);
}
void Store(unsigned address, unsigned word) {
    *reinterpret_cast<volatile Word*>(address) = word;
}
const volatile Float& FloatAt(unsigned address) {
    return *reinterpret_cast<const volatile Float*>(address);
}
const volatile Float& AsFloat(const volatile unsigned& word) {
    return *reinterpret_cast<const volatile Float*>(&word);
}
volatile Float& AsFloat(volatile unsigned& word) {
    return *reinterpret_cast<volatile Float*>(&word);
}
const volatile Float& Constant(unsigned address) { return FloatAt(address); }
inline void Ordered(long double& value) {
    asm volatile("" : "+t"(value) : : "memory");
}
inline __attribute__((always_inline))
void Publish(volatile unsigned& word, long double value) {
    asm volatile("fstps %0" : "=m"(AsFloat(word)) : "t"(value) : "st", "memory");
}
inline __attribute__((always_inline))
void PublishAt(unsigned address, long double value) {
    Publish(*reinterpret_cast<volatile Word*>(address), value);
}
inline __attribute__((always_inline))
void PublishKeep(volatile unsigned& word, long double& value) {
    asm volatile("fsts %0" : "=m"(AsFloat(word)), "+t"(value) : : "memory");
}
// FST keeps the wide midpoint/advance for comparison; the next iteration
// subsequently reloads its rounded F32 home.
__attribute__((noipa, force_align_arg_pointer))
bool BeforeFar(long double value, const volatile Float& far) {
    unsigned status;
    asm volatile("fldt %[value]\n\tfcomps %[far]\n\tfnstsw %%ax"
        : "=a"(status) : [value] "m"(value), [far] "m"(far) : "st", "memory");
    return (status & 0x0500u) == 0x0100u;
}
__attribute__((noipa, force_align_arg_pointer))
bool HasRatio(const volatile unsigned& word) {
    unsigned status;
    // Native compares twice and reloads the raw home between comparisons.
    asm volatile("flds %[value]\n\tfcomps %[zero]\n\tflds %[value]\n\t"
                 "fnstsw %%ax\n\ttest $5,%%ah\n\tjp 1f\n\tfchs\n\t"
                 "1: fcomps %[epsilon]\n\tfnstsw %%ax"
        : "=a"(status) : [value] "m"(AsFloat(word)),
          [zero] "m"(Constant(NFS_AT(sharedFloatZero))),
          [epsilon] "m"(Constant(NFS_AT(sharedFloat1eMinus5)))
        : "st", "cc", "memory");
    return (status & 0x4100u) == 0;
}
// The search reloads position between FCOMP and FNSTSW, retaining it for
// either the found-position FSTP or the next wide advance.
__attribute__((noipa, force_align_arg_pointer))
long double CompareAndHoldPosition(long double reached,
                                   const volatile unsigned& reference,
                                   const volatile unsigned& position,
                                   unsigned& status) {
    long double held;
    unsigned word;
    asm volatile("fldt %[reached]\n\tfcomps %[reference]\n\t"
                 "flds %[position]\n\tfnstsw %%ax"
        : "=t"(held), "=a"(word)
        : [reached] "m"(reached), [reference] "m"(AsFloat(reference)),
          [position] "m"(AsFloat(position)) : "memory");
    status = word;
    return held;
}
unsigned Count(unsigned array) {
    return reinterpret_cast<const attrib::Array*>(array)->Count();
}
}  // namespace

unsigned DrivetrainShiftPoints::Compute(void* transmission, void* engine,
                                        void* induction, float* primary,
                                        float* secondary, unsigned capacity) {
    ShiftPointArguments args{reinterpret_cast<unsigned>(transmission),
        reinterpret_cast<unsigned>(engine), reinterpret_cast<unsigned>(induction),
        reinterpret_cast<unsigned>(primary), reinterpret_cast<unsigned>(secondary), capacity};
    return ComputeBorrowed(args);
}

__attribute__((noipa, force_align_arg_pointer))
unsigned DrivetrainShiftPoints::ComputeBorrowed(ShiftPointArguments& args) {
    const unsigned capacity = args.capacityOrRatio;
    const unsigned secondary = args.secondary;
    if (capacity != 0) {
        const unsigned primary = args.primary;
        for (unsigned index = 0; index != capacity; ++index) {
            Store(primary + index * 4u, 0);
            Store(secondary + index * 4u, 0);
        }
    }
    const unsigned entries = Count(Read(args.transmission, 8));
    if (capacity < entries) return entries & 0xffffff00u;

    const unsigned engine = args.engine;
    const unsigned farBits = Read(Read(engine, 8), 0x58);
    const int limit = static_cast<int>(entries) - 1;
    if (limit > 2) {
        const unsigned induction = args.induction;
        unsigned secondaryCursor = secondary + 12;
        for (int index = 2; index < limit; ++index, secondaryCursor += 4) {
            unsigned current = Read(args.transmission, 8);
            unsigned element;
            if (static_cast<unsigned>(index) < Count(current))
                element = current + 8 + static_cast<unsigned>(index) * 4u;
            else element = reinterpret_cast<unsigned>(attrib::DefaultValuePtr(4));
            const unsigned ratio = Read(element, 0);
            current = Read(args.transmission, 8);
            args.capacityOrRatio = ratio;
            if (static_cast<unsigned>(index + 1) < Count(current))
                element = current + 12 + static_cast<unsigned>(index) * 4u;
            else element = reinterpret_cast<unsigned>(attrib::DefaultValuePtr(4));
            const unsigned record = Read(engine, 8);
            long double walked = AsFloat(farBits);
            walked += FloatAt(record + 0x5c);
            Ordered(walked);
            const unsigned step = Read(element, 0);
            walked *= Constant(NFS_AT(sharedGeneralHalf));
            volatile unsigned position;
            PublishKeep(position, walked);
            bool searching = BeforeFar(walked, AsFloat(farBits));
            bool found = false;
            while (searching) {
                const unsigned at = position;
                volatile unsigned raised;
                Publish(raised, EngineTuning::Boost({engine, induction,
                    0x3f800000u, at, 0, 0}) + Constant(NFS_AT(sharedUnitAndBaseInterface)));
                volatile unsigned reference;
                Publish(reference, attrib::Physics_Info_Torque(
                    reinterpret_cast<void*>(engine), std::bit_cast<float>(at)) * AsFloat(raised));

                long double reached;
                if (HasRatio(args.capacityOrRatio)) {
                    long double reciprocal = Constant(NFS_AT(sharedUnitAndBaseInterface));
                    reciprocal /= AsFloat(args.capacityOrRatio);
                    volatile unsigned storedReciprocal;
                    PublishKeep(storedReciprocal, reciprocal);
                    reciprocal *= AsFloat(step);
                    Ordered(reciprocal);
                    reciprocal *= AsFloat(position);
                    volatile unsigned mapped;
                    Publish(mapped, reciprocal);
                    const unsigned mappedBits = mapped;
                    volatile unsigned raisedMapped;
                    Publish(raisedMapped, EngineTuning::Boost({engine, induction,
                        0x3f800000u, mappedBits, 0, 0}) + Constant(NFS_AT(sharedUnitAndBaseInterface)));
                    reached = attrib::Physics_Info_Torque(reinterpret_cast<void*>(engine),
                        std::bit_cast<float>(mappedBits)) * AsFloat(raisedMapped);
                    Ordered(reached);
                    reached *= AsFloat(storedReciprocal);
                    Ordered(reached);
                    reached *= AsFloat(step);
                } else reached = Constant(NFS_AT(sharedFloatZero));

                unsigned status;
                long double held = CompareAndHoldPosition(reached, reference, position, status);
                if ((status & 0x4100u) == 0) {
                    PublishAt(args.primary + static_cast<unsigned>(index) * 4u, held);
                    found = true;
                    break;
                }
                held += Constant(NFS_AT(earlySharedFloatFifty));
                PublishKeep(position, held);
                searching = BeforeFar(held, AsFloat(farBits));
            }
            if (!found) {
                long double fallback = AsFloat(farBits);
                Ordered(fallback);
                const unsigned primary = args.primary;
                fallback -= Constant(NFS_AT(earlySharedFloatHundred));
                PublishAt(primary + static_cast<unsigned>(index) * 4u, fallback);
            }
            if (HasRatio(args.capacityOrRatio)) {
                long double mapped = AsFloat(step);
                Ordered(mapped);
                const unsigned primary = args.primary;
                mapped /= AsFloat(args.capacityOrRatio);
                Ordered(mapped);
                mapped *= FloatAt(primary + static_cast<unsigned>(index) * 4u);
                PublishAt(secondaryCursor, mapped);
            } else Store(secondaryCursor, 0);
        }
    }
    const unsigned maximum = Read(Read(engine, 8), 0x58);
    Store(args.primary + static_cast<unsigned>(limit) * 4u, maximum);
    return (static_cast<unsigned>(limit) & 0xffffff00u) | 1u;
}

__attribute__((naked, noipa))
unsigned DrivetrainShiftPoints::Entry(void*, void*, void*, float*, float*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %c[body]\n\t"
                 "add $4,%%esp\n\tret"
        : : [body] "i"(&DrivetrainShiftPoints::ComputeBorrowed) : "memory");
}
unsigned EngineSpline::ResolveShiftPoints() {
    return DrivetrainShiftPoints::Compute(&transmissionCollection, &engineCollection,
        &nosCollection, downshiftRpm, upshiftRpm, 10u);
}
unsigned NFS_THISCALL EngineSpline::ResolveShiftPointsEntry(EngineSpline* self) {
    return self->ResolveShiftPoints();
}
unsigned EngineSpline::ResetShifting() {
    angularRpm = 0.0f;
    shiftHold = 0.0f;
    simulationOutput = 0.0f;
    unk_6c = 2;
    selectedGear = 2;
    return DrivetrainShiftPoints::Compute(&transmissionCollection, &engineCollection,
        &nosCollection, downshiftRpm, upshiftRpm, 10u);
}
unsigned NFS_THISCALL EngineSpline::ResetShiftingEntry(EngineSpline* self) {
    return self->ResetShifting();
}
}  // namespace nfs::car
NFS_BIND_CODE(0x00673400, nfs::car::DrivetrainShiftPoints::Entry);
NFS_DIAGNOSTIC_CODE(0x00673400, nfs::car::DrivetrainShiftPoints::Entry);
NFS_BIND_CODE(0x00693280, nfs::car::EngineSpline::ResolveShiftPointsEntry);
NFS_DIAGNOSTIC_CODE(0x00693280, nfs::car::EngineSpline::ResolveShiftPointsEntry);
NFS_BIND_CODE(0x006a1430, nfs::car::EngineSpline::ResetShiftingEntry);
NFS_DIAGNOSTIC_CODE(0x006a1430, nfs::car::EngineSpline::ResetShiftingEntry);
