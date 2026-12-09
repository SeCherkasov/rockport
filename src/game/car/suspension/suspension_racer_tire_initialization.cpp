#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/car/suspension/suspensionracer_tire.h"
#include "game/math/vectors/vector_constants.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Accepted Wheel constructor contract; its implementation is not part of this owner.
namespace nfs::car { void* NFS_THISCALL Wheel_Wheel(void*, unsigned); }

namespace nfs::car {
union __attribute__((may_alias)) RacerTireRadiusArgument {
    volatile float value;
    volatile unsigned bits;
};
struct __attribute__((may_alias)) RacerTireConstructionArguments {
    RacerTireRadiusArgument radius;
    volatile int index;
    volatile unsigned firstSpecBits;
    volatile unsigned secondSpecBits;
};
struct __attribute__((may_alias)) RacerTireFrameArguments {
    volatile unsigned gripBits;
    volatile unsigned lateralBits;
    volatile unsigned tractionBits;
    volatile unsigned brakeBits;
};
static_assert(offsetof(RacerTireConstructionArguments, index) == 4);
static_assert(offsetof(RacerTireConstructionArguments, firstSpecBits) == 8);
static_assert(offsetof(RacerTireConstructionArguments, secondSpecBits) == 12);
static_assert(sizeof(RacerTireConstructionArguments) == 16);
static_assert(offsetof(RacerTireFrameArguments, lateralBits) == 4);
static_assert(offsetof(RacerTireFrameArguments, tractionBits) == 8);
static_assert(offsetof(RacerTireFrameArguments, brakeBits) == 12);
static_assert(sizeof(RacerTireFrameArguments) == 16);

namespace {
using AliasWord = unsigned __attribute__((may_alias));
template <class T> volatile AliasWord& Word(T& field) {
    static_assert(sizeof(T) == 4);
    return *reinterpret_cast<volatile AliasWord*>(&field);
}
inline __attribute__((always_inline)) long double
SelectRadius(const RacerTireRadiusArgument& input) {
    const auto& minimum = *reinterpret_cast<const volatile float*>(NFS_AT(earlySharedFloat0p1));
    long double selected;
    // Native compares and pops the first load, then samples the selected
    // input again. In particular unordered/equal values select the minimum.
    asm volatile("flds %1\n\tfcomps %2\n\tfnstsw %%ax\n\t"
                 "testb $0x41, %%ah\n\tjne 1f\n\tflds %1\n\tjmp 2f\n\t"
                 "1: flds %2\n\t2:"
                 : "=t"(selected) : "m"(input.value), "m"(minimum)
                 : "eax", "cc", "memory");
    return selected;
}
inline __attribute__((always_inline)) void
PublishRadius(SuspensionRacer_Tire& tire, long double selected) {
    asm volatile("fstps %0" : "=m"(tire.field_c4)
                 : "t"(selected) : "st", "memory");
}
__attribute__((force_align_arg_pointer)) void*
ConstructIncoming(SuspensionRacer_Tire* tire, RacerTireConstructionArguments* input) {
    return tire->Construct(*input);
}
__attribute__((force_align_arg_pointer)) unsigned
BeginIncoming(SuspensionRacer_Tire* tire, RacerTireFrameArguments* input) {
    return tire->BeginFrame(*input);
}
}  // namespace

SuspensionRacer_Tire* SuspensionRacer_Tire::Construct(RacerTireConstructionArguments& input) {
    SuspensionRacer_Tire* tire = this;
    asm volatile("" : "+r"(tire) : : "memory");
    Wheel_Wheel(tire, 1);
    const long double selectedRadius = SelectRadius(input.radius);
    // S+8 is retained before the radius publication, which may alias it.
    const int index = input.index;
    PublishRadius(*tire, selectedRadius);
    const unsigned firstSpec = input.firstSpecBits;
    Word(tire->field_f8) = static_cast<unsigned>(index);
    Word(tire->field_100) = firstSpec;
    const unsigned secondSpec = input.secondSpecBits;
    Word(tire->field_10c) = static_cast<unsigned>(index >> 1);
    Word(tire->field_104) = secondSpec;
    tire->ResetConstructedState();
    tire->PublishConstructionDefaults();
    return tire;
}

void SuspensionRacer_Tire::ResetConstructedState() {
    Word(field_c8) = 0;
    Word(field_cc) = 0;
    Word(field_d0) = 0;
    Word(field_d4) = 0;
    Word(field_d8) = 0;
    Word(field_dc) = 0;
    Word(field_e0) = 0;
    Word(field_e4) = 0;
    Word(field_f0) = 0;
    Word(field_f4) = 0;
    Word(field_fc) = 0;
    Word(field_108) = 0;
    Word(field_114) = 0;
    Word(field_118) = 0;
    Word(field_130) = 0;
    *reinterpret_cast<volatile unsigned char*>(&field_134) = 0;
    Word(field_13c) = 0;
}
void SuspensionRacer_Tire::PublishConstructionDefaults() {
    Word(field_e8) = 0x3f800000u;
    Word(field_ec) = 0x3f800000u;
    Word(field_110) = 0x3f800000u;
    Word(field_11c) = 0x3f800000u;
    Word(field_120) = 0x3f800000u;
    Word(field_124) = 0x3f000000u;
    Word(field_128) = 0x3f800000u;
    Word(field_12c) = 0x3f800000u;
    Word(field_138) = 1;
}

void SuspensionRacer_Tire::PrepareFrameDirection() {
    Word(field_5c) = ::nfs::math::vectorConstants.ReadZeroVectorBits(0);
    Word(field_60) = ::nfs::math::vectorConstants.ReadZeroVectorBits(1);
    const unsigned heldZ = ::nfs::math::vectorConstants.ReadZeroVectorBits(2);
    Word(field_d8) = 0;
    Word(field_dc) = 0;
    Word(field_64) = heldZ;
}
unsigned SuspensionRacer_Tire::BeginFrame(RacerTireFrameArguments& input) {
    Word(field_124) = input.gripBits;
    Word(field_e0) = 0;
    Word(field_e4) = 0;
    PrepareFrameDirection();
    Word(field_11c) = 0x3f800000u;
    const unsigned traction = input.tractionBits;
    Word(field_120) = 0x3f800000u;
    const unsigned lateral = input.lateralBits;
    Word(field_ec) = traction;
    const unsigned brake = input.brakeBits;
    Word(field_128) = lateral;
    Word(field_12c) = 0x3f800000u;
    Word(field_13c) = brake;
    return brake;
}

__attribute__((naked)) void* NFS_THISCALL
SuspensionRacer_Tire::ConstructEntry(void*, float, int, unsigned, unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $16"
                 : : "i"(&ConstructIncoming) : "memory");
}
__attribute__((naked)) unsigned NFS_THISCALL
SuspensionRacer_Tire::BeginFrameEntry(void*, unsigned, unsigned, unsigned, unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $16"
                 : : "i"(&BeginIncoming) : "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x0069D970, nfs::car::SuspensionRacer_Tire::ConstructEntry);
NFS_DIAGNOSTIC_CODE(0x0069D970, nfs::car::SuspensionRacer_Tire::ConstructEntry);
NFS_BIND_CODE(0x0068DFE0, nfs::car::SuspensionRacer_Tire::BeginFrameEntry);
NFS_DIAGNOSTIC_CODE(0x0068DFE0, nfs::car::SuspensionRacer_Tire::BeginFrameEntry);
