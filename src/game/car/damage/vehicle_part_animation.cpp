#include "game/math/scalar/fixed_point16_scale.h"
#include "game/car/damage/vehiclepartdamagebehaviour.h"

#include <bit>
#include "core/hook.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/original_data/shared/objects.h"

// Accepted matrix providers; their implementations remain outside this owner.
namespace nfs::math {
void CopyMatrix4x4_444fe0(void*, const void*);
void InvertAffine(void*, const void*);
void* MultiplyByTranslation_6bdd50(void*, const void*, const void*);
void* eRotateX(void*, const void*, unsigned);
void* eRotateY(void*, const void*, unsigned);
void* eRotateZ(void*, const void*, unsigned);
}
namespace nfs::world { void* eMulMatrix(void*, const void*, const void*); }

namespace nfs::car {
namespace {
using Word = unsigned __attribute__((may_alias));
using Float = float __attribute__((may_alias));
unsigned Read(unsigned address) { return *reinterpret_cast<const volatile Word*>(address); }
void* Pointer(unsigned address) { return reinterpret_cast<void*>(address); }

// Native slot 4 receives the table address in physical EAX, and has no stack words.
unsigned Prepare(void*, unsigned) __attribute__((naked, noipa));
unsigned Prepare(void*, unsigned) {
    asm volatile("push %ebp\n\t.cfi_adjust_cfa_offset 4\n\t"
                 ".cfi_offset 5,-8\n\tmov %esp,%ebp\n\t"
                 ".cfi_def_cfa_register 5\n\tmov 8(%ebp),%ecx\n\t"
                 "mov 12(%ebp),%eax\n\tand $-16,%esp\n\tcall *4(%eax)\n\t"
                 "mov %ebp,%esp\n\tpop %ebp\n\t.cfi_restore 5\n\t"
                 ".cfi_def_cfa 4,4\n\tret");
}

// Keep FLD/F32 multiplication and each FCHS/FSTP rounding in native order.
int Turn(const volatile Float* angle) __attribute__((noipa));
int Turn(const volatile Float* angle) {
    long double scaled;
    const auto* scale = reinterpret_cast<const volatile Float*>(::nfs::math::FixedPoint16ScaleAddress());
    asm volatile("flds %[angle]\n\tfmuls %[scale]\n\tfstpt %[wide]"
                 : [wide] "=m"(scaled) : [angle] "m"(*angle), [scale] "m"(*scale)
                 : "st", "memory");
    return ::nfs::math::IntegerConversion::ToInt32(scaled) / 360;
}
void Negate(const volatile Word* source, volatile Word* destination)
    __attribute__((noipa));
void Negate(const volatile Word* source, volatile Word* destination) {
    asm volatile("flds %[source]\n\tfchs\n\tfstps %[destination]"
                 : [destination] "=m"(*destination) : [source] "m"(*source)
                 : "st", "memory");
}

// Native aligned frame: held cells and pivot buffers retain their relation to
// the work matrix passed to providers. Unused words remain uninitialized.
struct alignas(16) AnimationFrame {
    volatile Word cells[36];
    void* At(unsigned byteOffset) { return const_cast<Word*>(cells) + byteOffset / 4; }
};
static_assert(sizeof(AnimationFrame) == 0x90);
}  // namespace

unsigned VehiclePartDamageBehaviour::AnimatePartIncoming(
    VehiclePartDamageBehaviour* self, const volatile unsigned* arguments) {
    AnimationFrame frame;
    frame.cells[8] = reinterpret_cast<unsigned>(self);
    const unsigned table = Read(reinterpret_cast<unsigned>(self));
    const unsigned prepared = Prepare(self, table);
    const unsigned index = arguments[0];  // Actual S4 is read after the callback.
    if (index > 0x17u) return prepared;

    unsigned holder = Read(reinterpret_cast<unsigned>(self) + 4u);
    const unsigned record = Read(reinterpret_cast<unsigned>(self) + 0x34u + index * 4u);
    const unsigned first = Read(holder + 0x1628u);
    const int last = std::bit_cast<int>(Read(holder + 0x162cu));
    frame.cells[6] = record;
    frame.cells[7] = first;
    if (std::bit_cast<int>(first) > last) return holder;

    const unsigned angles = arguments[1];
    const unsigned flag = (first + index * 5u) * 4u + 0xb84u;
    const unsigned basis = arguments[2];
    frame.cells[5] = flag;
    unsigned heldRecord = record;
    unsigned counter = first;
    for (;;) {
        const unsigned flagOffset = frame.cells[5];
        if ((*reinterpret_cast<const volatile unsigned char*>(holder + flagOffset) & 1u) != 0)
            return holder;
        if (heldRecord != 0u) {
            void* const work = frame.At(0x50);
            void* const target = Pointer(heldRecord + 0x20u);
            ::nfs::math::CopyMatrix4x4_444fe0(work, Pointer(basis));
            ::nfs::math::InvertAffine(work, work);
            ::nfs::world::eMulMatrix(target, Pointer(basis), work);

            const unsigned pivot = frame.cells[6] + 0x10u;
            const unsigned x = Read(pivot);
            const unsigned y = Read(pivot + 4u);
            const unsigned z = Read(pivot + 8u);
            frame.cells[9] = x;
            frame.cells[12] = x;
            frame.cells[10] = y;
            frame.cells[11] = z;
            frame.cells[13] = y;
            frame.cells[14] = z;
            ::nfs::math::MultiplyByTranslation_6bdd50(target, target, frame.At(0x30));

            const int xTurn = Turn(reinterpret_cast<const volatile Float*>(angles));
            ::nfs::math::eRotateX(target, target, static_cast<unsigned>(xTurn));
            const int yTurn = Turn(reinterpret_cast<const volatile Float*>(angles + 4u));
            ::nfs::math::eRotateY(target, target, static_cast<unsigned>(yTurn));
            const int zTurn = Turn(reinterpret_cast<const volatile Float*>(angles + 8u));
            ::nfs::math::eRotateZ(target, target, static_cast<unsigned>(zTurn));

            Negate(frame.cells + 9, frame.cells + 16);
            Negate(frame.cells + 10, frame.cells + 17);
            Negate(frame.cells + 11, frame.cells + 18);
            ::nfs::math::MultiplyByTranslation_6bdd50(target, target, frame.At(0x40));
            ::nfs::world::eMulMatrix(target, target, Pointer(basis));
            counter = frame.cells[7];
            heldRecord = frame.cells[6];
        }
        // Last matrix reply is overwritten by the fresh holder in native EAX.
        frame.cells[5] = frame.cells[5] + 4u;
        const unsigned savedOwner = frame.cells[8];
        holder = Read(savedOwner + 4u);
        const int freshLast = std::bit_cast<int>(Read(holder + 0x162cu));
        counter += 1u;
        frame.cells[7] = counter;
        if (std::bit_cast<int>(counter) > freshLast) return holder;
    }
}

unsigned VehiclePartDamageBehaviour::AnimatePart(unsigned index, const float* angles,
                                                const void* basis) {
    volatile unsigned arguments[3]{index, reinterpret_cast<unsigned>(angles),
                                   reinterpret_cast<unsigned>(basis)};
    return AnimatePartIncoming(this, arguments);
}

unsigned NFS_THISCALL VehiclePartDamageBehaviour::AnimatePartEntry(
    VehiclePartDamageBehaviour*, unsigned, const float*, const void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $12"
                 : : [body] "i"(&AnimatePartIncoming) : "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x0073e920, nfs::car::VehiclePartDamageBehaviour::AnimatePartEntry);
NFS_DIAGNOSTIC_CODE(0x0073e920, nfs::car::VehiclePartDamageBehaviour::AnimatePartEntry);
