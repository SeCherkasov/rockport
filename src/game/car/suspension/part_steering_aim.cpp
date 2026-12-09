#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/car/suspension/speed_aimed_part.h"
#include <bit>
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
int TableAngle(float, float);
}  // namespace nfs::math

namespace nfs::car {
struct __attribute__((may_alias)) PartSteeringArguments {
    volatile unsigned steer;
    volatile unsigned request;
};
struct __attribute__((may_alias)) CompoundPartSteeringArguments {
    volatile unsigned steer;
    volatile unsigned second;
    volatile unsigned third;
    volatile unsigned fourth;
};
static_assert(sizeof(PartSteeringArguments) == 8);
static_assert(sizeof(CompoundPartSteeringArguments) == 16);
namespace {
typedef void* SteeringPointer __attribute__((may_alias));
typedef float SteeringFloat __attribute__((may_alias));
typedef unsigned SteeringWord __attribute__((may_alias));
const volatile float& Constant(unsigned address) {
    return *reinterpret_cast<const volatile float*>(address);
}
void* HoldOwner(SpeedAimedPart* self) {
    void* owner = *reinterpret_cast<volatile SteeringPointer*>(
        reinterpret_cast<unsigned>(self) - 0x5cu);
    asm volatile("" : "+r"(owner) :: "memory");
    return owner;
}
}  // namespace

void SpeedAimedPart::CalculateSteeringAim(
    volatile unsigned& actual, void* heldOwner, volatile float& output) {
    float direction[3];
    GatherBodyDirection(heldOwner, direction);
    const bool reversed = *reinterpret_cast<volatile SteeringFloat*>(&actual) <
        Constant(NFS_AT_INT(sharedFloatZero));
    unsigned x;
    if (reversed) {
        volatile float negated;
        asm volatile("flds %1; fchs; fstps %0"
            : "=m"(negated) : "m"(actual) : "st", "memory");
        x = *reinterpret_cast<const volatile SteeringWord*>(&negated);
    } else {
        x = actual;
    }
    asm volatile("" : "+r"(x) :: "memory");
    volatile float y = static_cast<float>(static_cast<long double>(direction[0]) *
        Constant(NFS_AT_INT(sharedGeneralHalf)));
    const unsigned angle = static_cast<unsigned short>(
        ::nfs::math::TableAngle(y, std::bit_cast<float>(x)));
    actual = angle;
    long double value = static_cast<long double>(static_cast<int>(actual)) *
        Constant(NFS_AT_INT(sharedSignedFixed15Unit));
    asm volatile("" : "+t"(value) :: "memory");
    if (reversed) asm volatile("fchs" : "+t"(value));
    output = static_cast<float>(value);
}

void SpeedAimedPart::SetSteeringAim(PartSteeringArguments& actual) {
    unsigned request = actual.request;
    asm volatile("" : "+r"(request) :: "memory");
    void* const owner = HoldOwner(this);
    steeringRequest = request;
    unk_d4 = 0;
    unk_cc = 0;
    CalculateSteeringAim(actual.steer, owner, steeringAngle);
}

void SpeedAimedPart::SetCompoundSteeringAim(CompoundPartSteeringArguments& actual) {
    // Native holds fourth, third, then second before the first publication.
    unsigned fourth = actual.fourth;
    asm volatile("" : "+r"(fourth) :: "memory");
    unsigned third = actual.third;
    asm volatile("" : "+r"(third) :: "memory");
    unsigned second = actual.second;
    asm volatile("" : "+r"(second) :: "memory");
    compoundFourth = fourth;
    compoundSecond = second;
    // This owner load is after DC, before E0 and the two clear stores.
    void* const owner = HoldOwner(this);
    compoundThird = third;
    unk_ec = 0;
    unk_e4 = 0;
    CalculateSteeringAim(actual.steer, owner, compoundAngle);
}

__attribute__((force_align_arg_pointer, noinline, used))
void PartSteeringBorrowed(SpeedAimedPart* self, PartSteeringArguments* actual) {
    self->SetSteeringAim(*actual);
}
__attribute__((force_align_arg_pointer, noinline, used))
void CompoundPartSteeringBorrowed(SpeedAimedPart* self, CompoundPartSteeringArguments* actual) {
    self->SetCompoundSteeringAim(*actual);
}
__attribute__((naked, noipa))
void NFS_THISCALL SpeedAimedPart::SteeringEntry(void*, float, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %P0\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
                 :: "i"(&PartSteeringBorrowed) : "memory");
}
__attribute__((naked, noipa))
void NFS_THISCALL SpeedAimedPart::CompoundSteeringEntry(void*, float, unsigned, unsigned, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %P0\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $16"
                 :: "i"(&CompoundPartSteeringBorrowed) : "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x006ae570, nfs::car::SpeedAimedPart::SteeringEntry);
NFS_DIAGNOSTIC_CODE(0x006ae570, nfs::car::SpeedAimedPart::SteeringEntry);
NFS_BIND_CODE(0x006ae630, nfs::car::SpeedAimedPart::CompoundSteeringEntry);
NFS_DIAGNOSTIC_CODE(0x006ae630, nfs::car::SpeedAimedPart::CompoundSteeringEntry);
