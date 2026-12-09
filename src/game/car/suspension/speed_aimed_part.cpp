#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/car/suspension/speed_aimed_part.h"
#include <bit>
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
int TableAngle(float, float);
}  // namespace nfs::math

namespace nfs::car {
typedef unsigned AimWord __attribute__((may_alias));
struct __attribute__((may_alias)) SpeedAimArguments {
    volatile AimWord speed;
    volatile AimWord request;
};
static_assert(sizeof(SpeedAimArguments) == 8);
namespace {
using BodyFn = void* NFS_THISCALL(void*);
using DirectionFn = void NFS_THISCALL(void*, float*);
struct OwnerTable { unsigned char unk_00[0x54]; BodyFn* body; };
struct BodyTable { unsigned char unk_00[0x4c]; DirectionFn* direction; };
static_assert(offsetof(OwnerTable, body) == 0x54);
static_assert(offsetof(BodyTable, direction) == 0x4c);
typedef void* AimPointer __attribute__((may_alias));
typedef float AimFloat __attribute__((may_alias));
template<class T> T* TableOf(void* object) {
    return *reinterpret_cast<T* volatile*>(object);
}
const volatile float& Constant(unsigned address) {
    return *reinterpret_cast<const volatile float*>(address);
}
}  // namespace

void SpeedAimedPart::GatherBodyDirection(void* heldOwner, float* direction) {
    void* const body = TableOf<OwnerTable>(heldOwner)->body(heldOwner);
    TableOf<BodyTable>(body)->direction(body, direction);
}

void SpeedAimedPart::PublishAim(
    SpeedAimArguments& arguments, bool reversed, unsigned angle) {
    // AX is zero-extended into the original first incoming word, then FILDed.
    arguments.speed = angle;
    long double value = static_cast<long double>(static_cast<int>(arguments.speed)) *
        Constant(NFS_AT_INT(sharedSignedFixed15Unit));
    asm volatile("" : "+t"(value) :: "memory");
    if (reversed) asm volatile("fchs" : "+t"(value));
    aimedAngle = static_cast<float>(value);
}

void SpeedAimedPart::Aim(SpeedAimArguments& arguments) {
    unsigned request = arguments.request;
    asm volatile("" : "+r"(request) :: "memory");
    // The owner word precedes this subobject by 0x5c; its lifetime is not owned here.
    void* owner = *reinterpret_cast<volatile AimPointer*>(
        reinterpret_cast<unsigned>(this) - 0x5cu);
    asm volatile("" : "+r"(owner) :: "memory");
    requestWord = request;
    unk_c4 = 0;
    unk_bc = 0;
    float direction[3];
    GatherBodyDirection(owner, direction);

    const bool reversed = *reinterpret_cast<volatile AimFloat*>(&arguments.speed) <
        Constant(NFS_AT_INT(sharedFloatZero));
    unsigned x;
    if (reversed) {
        // Native negates and rounds X before evaluating the direction product.
        volatile float negated;
        asm volatile("flds %1; fchs; fstps %0"
            : "=m"(negated) : "m"(arguments.speed) : "st", "memory");
        x = *reinterpret_cast<const volatile AimWord*>(&negated);
    } else {
        // Positive, equal, and unordered paths transport the late word unchanged.
        x = arguments.speed;
    }
    asm volatile("" : "+r"(x) :: "memory");
    volatile float y = static_cast<float>(static_cast<long double>(direction[2]) *
        Constant(NFS_AT_INT(sharedGeneralHalf)));
    const unsigned angle = static_cast<unsigned short>(
        ::nfs::math::TableAngle(y, std::bit_cast<float>(x)));
    PublishAim(arguments, reversed, angle);
}

__attribute__((force_align_arg_pointer, noinline, used))
void SpeedAimBorrowed(SpeedAimedPart* self, SpeedAimArguments* arguments) {
    self->Aim(*arguments);
}

__attribute__((naked, noipa))
void NFS_THISCALL SpeedAimedPart::AimEntry(void*, float, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %P0\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
                 :: "i"(&SpeedAimBorrowed) : "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x006ae4b0, nfs::car::SpeedAimedPart::AimEntry);
NFS_DIAGNOSTIC_CODE(0x006ae4b0, nfs::car::SpeedAimedPart::AimEntry);
